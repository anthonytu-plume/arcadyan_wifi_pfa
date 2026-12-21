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

/*
 * NVRAM variable manipulation (common)
 *
 * Copyright Open Broadcom Corporation
 *
 * NVRAM emulation interface
 *
 * $Id:$
 */
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

#include <sys/socket.h>
#include <linux/netlink.h>
#include <errno.h>
#include <string.h>
#include <bcmnvram.h>

#include "os_defs.h"
#include "nvram_debug.h"
#include "staged.h"
#include "nvram_common.h"
#include "nvram_file.h"
#include "nvram_hash.h"
#include "nvram_api.h"
#include "nvram_netlink.h"
#include "genutil_bcmstdlib_s.h"


// This variable is only used in CMS and BDK mode.  Just provide the variable
// here so BASESHELL compiles will still work.
int isNvramCmd = 0;

/*
 * PRE_COMMIT_NVRAM_FILE(in memory) is the file to store userspace nvram settings
 * temporarily while doing nvram set or unset.
 * When "nvram commit" is issued, the settings in PRE_COMMIT_NVRAM_FILE would be
 * merged into COMMITTED_NVRAM_FILE(in memory), and then save back the committed
 * result to USER_NVRAM_FILE(in flash)
*/
#define NVRAM_STAGED_DIR "/var/run/wlnvram"
#define PRE_COMMIT_NVRAM_FILE NVRAM_STAGED_DIR "/prec_nvf_staged"
#define COMMITTED_NVRAM_FILE NVRAM_STAGED_DIR "/commit_nvf_staged"

static int ensure_staged_dir(void)
{
	struct stat st;
	int dirfd;

	/* Attempt to open the directory directly without following symlinks */
	dirfd = open(NVRAM_STAGED_DIR, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (dirfd >= 0)
	{
		if (fstat(dirfd, &st) == 0 && st.st_uid == 0 && S_ISDIR(st.st_mode))
		{
			if ((st.st_mode & 0777) != 0700)
			{
				if (fchmod(dirfd, 0700) != 0)
				{
					log_error("fchmod() failed for %s, error=%s",
						NVRAM_STAGED_DIR, strerror(errno));
					close(dirfd);
					return -1;
				}
			}
			close(dirfd);
			return 0;
		}
		close(dirfd);
	}

	/* Directory does not exist or is invalid/rogue; inspect with lstat */
	if (lstat(NVRAM_STAGED_DIR, &st) == 0)
	{
		if (st.st_uid != 0 || !S_ISDIR(st.st_mode))
		{
			if (S_ISDIR(st.st_mode))
			{
				if (rmdir(NVRAM_STAGED_DIR) != 0)
				{
					log_error("rmdir() failed for %s, error=%s",
						NVRAM_STAGED_DIR, strerror(errno));
					return -1;
				}
			}
			else
			{
				if (unlink(NVRAM_STAGED_DIR) != 0)
				{
					log_error("unlink() failed for %s, error=%s",
						NVRAM_STAGED_DIR, strerror(errno));
					return -1;
				}
			}
		}
	}

	if (mkdir(NVRAM_STAGED_DIR, 0700) != 0 && errno != EEXIST)
	{
		log_error("mkdir() failed for %s, error=%s", NVRAM_STAGED_DIR, strerror(errno));
		return -1;
	}

	dirfd = open(NVRAM_STAGED_DIR, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
	if (dirfd < 0)
	{
		log_error("open() failed for %s after mkdir, error=%s",
			NVRAM_STAGED_DIR, strerror(errno));
		return -1;
	}

	if (fstat(dirfd, &st) != 0 || !S_ISDIR(st.st_mode) || st.st_uid != 0)
	{
		log_error("Failed to validate directory %s", NVRAM_STAGED_DIR);
		close(dirfd);
		return -1;
	}

	if ((st.st_mode & 0777) != 0700)
	{
		if (fchmod(dirfd, 0700) != 0)
		{
			log_error("fchmod() failed for %s, error=%s",
				NVRAM_STAGED_DIR, strerror(errno));
			close(dirfd);
			return -1;
		}
	}

	close(dirfd);
	return 0;
}

static StagedInfo *nvram_staged_init(const char *staged_file)
{
	if (ensure_staged_dir() != 0)
	{
		log_error("Failed to ensure staged directory %s", NVRAM_STAGED_DIR);
		return NULL;
	}
	return staged_init(staged_file);
}

struct noncms_commit_ctx {
	StagedInfo *commit_nvf_si;
	staged_tuple_t *tuples;
	int tuple_cnt;
	int tuple_max;
	int error;
};

pthread_mutex_t nvram_op_mutex;
#define nvram_op_unlock()  pthread_mutex_unlock(&nvram_op_mutex)
#define nvram_op_lock()    pthread_mutex_lock(&nvram_op_mutex)

struct priv_data { void *mapped_data; void *fp; };

static char *_nvram_get(const char *name, UBOOL8 use_hash);
static char *_nvram_kget(const char *name, UBOOL8 use_hash);
static int print_nvram_entry(const char *entry, void *data);

static int print_nvram(const char *nvname, const char *value, void *data)
{
	if (nvname == NULL)
	{
		log_error("invalid nvname");
	}
	else
	{
		if (value)
		{
			int max_len = MAX_NVRAM_NAME_SIZE + MAX_NVRAM_VALUE_SIZE + 1;
			char entry[max_len];

			memset(entry, 0, sizeof(entry));
			snprintf(entry, max_len, "%s=%s", nvname, value);
			print_nvram_entry((char *)&entry, data);
		}
	}
	return 0;
}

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
			/* if data is specified, it would be the stream for writing to a buffer */
			FILE *stream = (FILE*) data;
			fprintf(stream, "%s\n", entry);
		}
		else
		{
			printf("%s\n", entry);
		}
	}
	return 0;
}

/* pd->mapped_data is a json_object* parsed once by the caller (see
 * nvram_getall()/nvram_dump()), not a raw string -- this is called once per
 * entry in the committed file's dump, so re-parsing it here would be the
 * same O(N) parse-per-entry cost this module has otherwise moved away from.
 */
static int filter_print_nvram(const char *nvname, const char *value, void *data)
{
	struct priv_data *pd = NULL;
	UBOOL8 exist = FALSE;

	if (data == NULL)
		return 0;

	pd = (struct priv_data*) data;

	if (pd->mapped_data != NULL)
	{
		char *val = nvc_list_get_from_jlist((json_object*) pd->mapped_data, nvname, &exist);
		if (val != NULL)
		{
			free(val);
		}
	}

	if (!exist)
	{
		return print_nvram(nvname, value, (void*) pd->fp);
	}
	return 0;
}

static int list_add(const char *nvname, const char *value, void *data)
{
	if (data)
	{
		json_object *list = (json_object*) data;
		nvc_list_update_from_jlist(list, nvname, value);
	}
	return 0;
}

static int load_nvf(char* mapped_data, void *data __attribute__ ((unused)))
{
	char *result = NULL;
	json_object *list = NULL;

	if (mapped_data && strlen(mapped_data) == 0)
	{
		if (nvram_file_init(USER_NVRAM_FILE_NAME) == 0)
		{
			list = json_object_new_object();
			nvram_file_load(list_add, list);
			result = nvc_list_object_to_string(list);
			if (result)
			{
				if (strlen(result) < MAX_STAGED_FILE_LEN)
				{
					strlcpy(mapped_data, result, MAX_STAGED_FILE_LEN);
				}
				else
				{
					log_error("nvram data %zu exceeds "
						"mapped region capacity %u",
						strlen(result), MAX_STAGED_FILE_LEN);
				}
				free(result);
			}
			json_object_put(list);
			nvram_file_deinit();
		}
	}
	return 0;
}

static int save_nvf(char* mapped_data, void *data __attribute__ ((unused)))
{
	int ret = -1;

	if (mapped_data && strlen(mapped_data) != 0)
	{
		if (nvram_file_init(USER_NVRAM_FILE_NAME) == 0)
		{
			ret = nvram_file_save(mapped_data);
			nvram_file_deinit();
		}
	}
	return ret;
}

static int dup_mapped_data(char* mapped_data, void *data)
{
	if (mapped_data && strlen(mapped_data) != 0)
	{
		/* copy mapped data */
		if (data)
		{
			FILE *stream = (FILE*)data;
			fprintf(stream, "%s", mapped_data);
		}
	}
	return 0;
}

static int kernel_nvrams_dump(void *to_where)
{
	int ret = -1;
	char *buf;

	buf = malloc(MAX_NVRAM_SPACE);
	if (!buf) {
		log_error("Could not allocate memory");
		return ret;
	}

	nvram_op_lock();
	/* get whole nvrams from RB-tree */
	if ((ret = common_nvram_kernel_getall(buf, MAX_NVRAM_SPACE)) == 0)
	{
		char *entry;
		for (entry = buf; *entry; entry += strlen(entry) + 1)
		{
			/* each entry is a formatted nvram data like "nvname=value" */
			print_nvram_entry(entry, to_where);
		}
	}
	nvram_op_unlock();
	free(buf);
	return ret;
}

static int kernel_nvrams_save(const FILE *fp, void *data __attribute__ ((unused)))
{
	return kernel_nvrams_dump((void*) fp);
}

static int noncms_staged_foreach(const char *nvname, const char *value, void *data)
{
	struct noncms_commit_ctx *ctx = (struct noncms_commit_ctx *)data;
	char *new_value = NULL;
	char *new_name = NULL;
	staged_tuple_t *new_tuples;

	if (ctx == NULL || ctx->commit_nvf_si == NULL)
	{
		log_error("noncms_staged_foreach: ctx or commit_nvf_si is NULL");
		return -1;
	}

	if (ctx->error)
	{
		return -1; /* Skip remaining items if we previously hit an error */
	}

	if (!nvname)
	{
		log_error("noncms_staged_foreach: nvname is NULL, skipping");
		return 0;
	}

	if (ctx->tuple_cnt >= ctx->tuple_max)
	{
		int new_max = (ctx->tuple_max == 0) ? 8192 : ctx->tuple_max * 2;
		new_tuples = realloc(ctx->tuples, new_max * sizeof(staged_tuple_t));
		if (!new_tuples)
		{
			log_error("Out of memory in noncms_staged_foreach");
			ctx->error = 1;
			return -1;
		}
		ctx->tuple_max = new_max;
		ctx->tuples = new_tuples;
	}

	if (value != NULL)
	{
		new_value = strdup(value);
		if (!new_value)
		{
			log_error("Out of memory duplicating value for %s", nvname);
			ctx->error = 1;
			return -1;
		}
	}

	new_name = strdup(nvname);
	if (!new_name)
	{
		log_error("Out of memory duplicating nvname %s", nvname);
		if (new_value)
			free(new_value);
		ctx->error = 1;
		return -1;
	}

	ctx->tuples[ctx->tuple_cnt].name = new_name;
	ctx->tuples[ctx->tuple_cnt].value = new_value;
	ctx->tuple_cnt++;

	return 0;
}

static int noncms_prepare_staged_commit(void *data)
{
	struct noncms_commit_ctx *ctx = (struct noncms_commit_ctx *)data;

	if (!ctx)
	{
		log_error("noncms_prepare_staged_commit: ctx is NULL");
		return -1;
	}

	ctx->commit_nvf_si = nvram_staged_init(COMMITTED_NVRAM_FILE);
	if (ctx->commit_nvf_si == NULL)
	{
		log_error("nvram_staged_init() error!!");
		return -1;
	}

	/* check if COMMITTED_NVRAM_FILE is empty? if so, load the nvram settings as
	 * the initial data from NVRAM_FILE to COMMITTED_NVRAM_FILE.
	 */
	staged_raw_execute(ctx->commit_nvf_si, load_nvf, NULL);

	ctx->tuple_max = 8192;
	ctx->tuples = calloc(ctx->tuple_max, sizeof(staged_tuple_t));
	if (!ctx->tuples)
	{
		log_error("Out of memory in noncms_prepare_staged_commit");
		staged_free(ctx->commit_nvf_si);
		ctx->commit_nvf_si = NULL;
		return -1;
	}

	return 0;
}

static int noncms_apply_staged_commit(void *data)
{
	struct noncms_commit_ctx *ctx = (struct noncms_commit_ctx *)data;

	if (!ctx)
	{
		log_error("noncms_apply_staged_commit: ctx is NULL");
		return -1;
	}
	if (ctx->error)
	{
		log_error("noncms_apply_staged_commit: aborting due to previous error");
		return -1;
	}

	if (ctx->commit_nvf_si && ctx->tuple_cnt > 0)
	{
		if (staged_set_multi(ctx->commit_nvf_si, ctx->tuples, ctx->tuple_cnt) != STAGED_OK)
			return -1;
	}
	return 0;
}

static int noncms_cleanup_staged_commit(void *data)
{
	struct noncms_commit_ctx *ctx = (struct noncms_commit_ctx *)data;

	if (ctx)
	{
		if (ctx->tuples)
		{
			int i;
			for (i = 0; i < ctx->tuple_cnt; i++)
			{
				if (ctx->tuples[i].name)
				{
					free((void *)ctx->tuples[i].name);
					ctx->tuples[i].name = NULL;
				}
				if (ctx->tuples[i].value)
				{
					free((void *)ctx->tuples[i].value);
					ctx->tuples[i].value = NULL;
				}
			}

			free(ctx->tuples);
			ctx->tuples = NULL;
		}
		ctx->tuple_cnt = 0;
		ctx->tuple_max = 0;

		if (ctx->commit_nvf_si)
		{
			staged_free(ctx->commit_nvf_si);
			ctx->commit_nvf_si = NULL;
		}
	}
	return 0;
}

/* No-op: non-CMS builds have no MDM mapped/unmapped concept to migrate. */
int nvram_migrate(void)
{
	return 0;
}

int nvram_commit(void)
{
	int ret = 0;
	StagedInfo *prec_nvf_si;
	StagedInfo *commit_nvf_si;
	struct noncms_commit_ctx *ctx;

	ctx = calloc(1, sizeof(struct noncms_commit_ctx));
	if (ctx == NULL)
	{
		log_error("out of memory for noncms_commit_ctx");
		return -1;
	}

	prec_nvf_si = nvram_staged_init(PRE_COMMIT_NVRAM_FILE);
	if (prec_nvf_si == NULL)
	{
		log_error("nvram_staged_init() error!!");
		free(ctx);
		return -1;
	}
	if (staged_commit(prec_nvf_si,
		&noncms_prepare_staged_commit,
		&noncms_staged_foreach,
		&noncms_apply_staged_commit,
		&noncms_cleanup_staged_commit,
		ctx) != STAGED_OK)
	{
		log_error("staged_commit failed!");
		ret = -1;
	}
	staged_free(prec_nvf_si);

	/* Guarantee cleanup in case staged_commit aborted early and didn't call cleanup() */
	noncms_cleanup_staged_commit(ctx);
	free(ctx);

	if (ret != 0)
	{
		return ret;
	}

	/* sync to user nvram file */
	commit_nvf_si = nvram_staged_init(COMMITTED_NVRAM_FILE);
	if (commit_nvf_si == NULL)
	{
		log_error("staged_init() error!!");
		return -1;
	}
	if (STAGED_OK != staged_raw_execute(commit_nvf_si, save_nvf, NULL))
	{
		ret = -1;
	}
	staged_free(commit_nvf_si);

#ifdef KERNEL_NVRAM_AUTO_SET
	if (nvram_kcommit() != 0)
	{
		ret = -1;
	}
#endif
	return ret;
}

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
	StagedRet ret;
	char value[MAX_NVRAM_VALUE_SIZE];
	char *result = NULL;
	StagedInfo *prec_nvf_si;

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

	prec_nvf_si = nvram_staged_init(PRE_COMMIT_NVRAM_FILE);
	if (prec_nvf_si == NULL)
	{
		log_error("staged_init() error!!");
		return result;
	}

	/* 1. Search PRE_COMMIT_NVRAM_FILE for uncommitted changes first. */
	ret = staged_get(prec_nvf_si, name, (char *)&value, sizeof(value));

	if (ret == STAGED_OK)
	{
		result = strdup((char *)&value);
	}
	else if (ret == STAGED_NOT_FOUND)
	{
		/* 2. if not found, then search COMMITTED_NVRAM_FILE instead. */
		StagedInfo *commit_nvf_si;

		commit_nvf_si = nvram_staged_init(COMMITTED_NVRAM_FILE);
		if (commit_nvf_si == NULL)
		{
			log_error("staged_init() error!!");
			return result;
		}

		/* check if COMMITTED_NVRAM_FILE is empty? if so, load the nvram settings
		 * as the initial data from NVRAM_FILE to COMMITTED_NVRAM_FILE.
		 */
		staged_raw_execute(commit_nvf_si, load_nvf, NULL);

		ret = staged_get(commit_nvf_si, name, (char *)&value, sizeof(value));
		if (ret == STAGED_OK)
		{
			result = strdup((char *)&value);
		}
		else
		{
			log_debug("#### nvname not found in nvram file. ####");
		}

		staged_free(commit_nvf_si);
	}

	staged_free(prec_nvf_si);

	if (use_hash == TRUE)
	{
		if (result != NULL)
		{
			nvram_op_lock();
			nvram_hash_init();
			nvram_hash_update(name, (const char*)&value);
			free(result);
			result = nvram_hash_get(name);
			nvram_op_unlock();
		}
	}

	return result;
}

char *nvram_get_bitflag(const char *name, const int bit)
{
	return common_nvram_get_bitflag(name, bit);
}

int nvram_set_bitflag(const char *name, const int bit, const int value)
{
	return common_nvram_set_bitflag(name, bit, value);
}

int nvram_set(const char *name, const char *value)
{
	int ret = 0;
	StagedInfo *prec_nvf_si;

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

	/*
	 * Workaround for BTEST build. Once we support "nvram kset" to write into RB-tree,
	 * the workaround can be removed and should replace "nvram set" with "nvram kset"
	 * in wl_ko.sh.
	 */
#ifdef BTEST
	nvram_op_lock();
	common_nvram_kernel_set(name, value);
	nvram_op_unlock();
#endif

	prec_nvf_si = nvram_staged_init(PRE_COMMIT_NVRAM_FILE);
	if (prec_nvf_si == NULL)
	{
		log_error("staged_init() error!!");
		return -1;
	}

	if (STAGED_OK != staged_set(prec_nvf_si, name, value))
	{
		ret = -1;
	}

	staged_free(prec_nvf_si);

	return ret;
}

int nvram_getall(char *buf, int count)
{
	int ret = 0;
	StagedInfo *prec_nvf_si;
	StagedInfo *commit_nvf_si;
	struct priv_data *pd;
	FILE *stream = NULL;
	size_t buff_size = 0;
	char *buff_mapped_data = NULL;
	char *buff_out = NULL;

	/* 1. Dump out all "set" NVRAM configurations in PRE_COMMIT_NVRAM_FILE. */
	prec_nvf_si = nvram_staged_init(PRE_COMMIT_NVRAM_FILE);
	if (prec_nvf_si == NULL)
	{
		log_error("staged_init() error!!");
		return -1;
	}

	stream = open_memstream(&buff_mapped_data, &buff_size);
	if (stream == NULL)
	{
		log_error("open_memstream() error!!");
		staged_free(prec_nvf_si);
		return -1;
	}

	/* just copy nvram data into buff_mapped_data */
	staged_raw_execute(prec_nvf_si, &dup_mapped_data, (void*)stream);

	fflush(stream);
	fclose(stream);
	staged_free(prec_nvf_si);

	buff_size = 0;
	stream = open_memstream(&buff_out, &buff_size);
	if (stream == NULL)
	{
		log_error("open_memstream() error!!");
		free(buff_mapped_data);
		return -1;
	}

	/* print out nvrams from buff_mapped_data to buff_out in different format;
	 * parse once and reuse the same json_object for the dedup check below.
	 */
	json_object *mapped_jlist = nvc_list_parse(buff_mapped_data);
	if (mapped_jlist != NULL)
	{
		nvc_list_for_each_jlist(mapped_jlist, print_nvram, (void*)stream);
	}

	/* 2. Dump out NVRAM configurations in COMMITTED_NVRAM_FILE. */
	commit_nvf_si = nvram_staged_init(COMMITTED_NVRAM_FILE);
	if (commit_nvf_si == NULL)
	{
		log_error("staged_init() error!!");
		fclose(stream);
		json_object_put(mapped_jlist);
		free(buff_mapped_data);
		free(buff_out);
		return -1;
	}

	/* this is the private data we have to pass for filter_print_nvram() */
	pd = malloc(sizeof(struct priv_data));
	if (pd != NULL)
	{
		/* contain the parsed nvram data from step1 */
		pd->mapped_data = (void*) mapped_jlist;
		pd->fp = (void*) stream;

		staged_dump(commit_nvf_si, &filter_print_nvram, (void*) pd);

		free(pd);
	}

	staged_free(commit_nvf_si);
	json_object_put(mapped_jlist);
	free(buff_mapped_data);


	/* 3. Dump out NVRAM configurations in kernel */
	ret = kernel_nvrams_dump((void*) stream);

	fflush(stream);
	fclose(stream);

	log_debug("count=%d, size=%lu", count, (unsigned long) buff_size);
	if (count > 0)
	{
		strlcpy(buf, buff_out, (size_t) count);
	}

	free(buff_out);

	return ret;
}

int nvram_unset(const char *name)
{
	return nvram_set(name, NULL);
}

int _nvram_set_multi(const nvram_tuple_t *tuples, int count)
{
	int ret = 0;
#if defined(KERNEL_NVRAM_AUTO_SET) || defined(BTEST)
	int i;
#endif
	StagedInfo *prec_nvf_si;
#ifdef KERNEL_NVRAM_AUTO_SET
	int *is_kernel_nvram = NULL;
	int staged_count = 0;
	staged_tuple_t *staged_tuples = NULL;
#endif

	if (tuples == NULL || count <= 0)
		return -1;

#ifdef KERNEL_NVRAM_AUTO_SET
	is_kernel_nvram = calloc(count, sizeof(int));
	if (!is_kernel_nvram)
		return -1;

	for (i = 0; i < count; i++) {
		if (match_kernel_nvram(tuples[i].name) == 1) {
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

	prec_nvf_si = nvram_staged_init(PRE_COMMIT_NVRAM_FILE);
	if (prec_nvf_si == NULL)
	{
		log_error("staged_init() error!!");
#ifdef KERNEL_NVRAM_AUTO_SET
		free(is_kernel_nvram);
#endif
		return -1;
	}

#ifdef KERNEL_NVRAM_AUTO_SET
	staged_tuples = malloc(count * sizeof(staged_tuple_t));
	if (!staged_tuples) {
		staged_free(prec_nvf_si);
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
		if (STAGED_OK != staged_set_multi(prec_nvf_si, staged_tuples, staged_count)) {
			ret = -1;
		}
	}
	free(staged_tuples);
#else
	if (STAGED_OK != staged_set_multi(prec_nvf_si, (const staged_tuple_t *)tuples, count))
	{
		ret = -1;
	}
#endif /* KERNEL_NVRAM_AUTO_SET */

	staged_free(prec_nvf_si);

#ifdef KERNEL_NVRAM_AUTO_SET
	if (is_kernel_nvram) {
		free(is_kernel_nvram);
	}
#endif

	return ret;
}

int __attribute__ ((weak))
nvram_set_multi(const nvram_tuple_t *tuples, int count)
{
	return _nvram_set_multi(tuples, count);
}

int nvram_ugetall(char *buf, int count)
{
	log_error("nvram_ugetall() is not implemented for nonCMS !!");
	return -1;
}

int nvram_dump(void)
{
	int ret = 0;
	StagedInfo *prec_nvf_si;
	StagedInfo *commit_nvf_si;
	struct priv_data *pd = NULL;
	FILE *stream = NULL;
	size_t buff_size;
	char *buff_mapped_data = NULL;

	printf("/---------------------------------/\n");
	printf("/|       UserSpace NVRAMs        |/\n");
	printf("/---------------------------------/\n");

	/* 1. Dump out all "set" NVRAM configurations in PRE_COMMIT_NVRAM_FILE. */
	prec_nvf_si = nvram_staged_init(PRE_COMMIT_NVRAM_FILE);
	if (prec_nvf_si == NULL)
	{
		log_error("staged_init() error!!");
		return -1;
	}

	stream = open_memstream(&buff_mapped_data, &buff_size);
	if (stream == NULL)
	{
		log_error("open_memstream() error!!");
		staged_free(prec_nvf_si);
		return -1;
	}

	/* just copy nvram data into buff_mapped_data */
	staged_raw_execute(prec_nvf_si, &dup_mapped_data, (void*)stream);

	fflush(stream);
	fclose(stream);
	staged_free(prec_nvf_si);

	/* print out nvrams from buff_mapped_data to stdout; parse once and
	 * reuse the same json_object for the dedup check below.
	 */
	json_object *mapped_jlist = nvc_list_parse(buff_mapped_data);
	if (mapped_jlist != NULL)
	{
		nvc_list_for_each_jlist(mapped_jlist, &print_nvram, NULL);
	}

	/* 2. Dump out NVRAM configurations in COMMITTED_NVRAM_FILE. */
	commit_nvf_si = nvram_staged_init(COMMITTED_NVRAM_FILE);
	if (commit_nvf_si == NULL)
	{
		log_error("staged_init() error!!");
		json_object_put(mapped_jlist);
		free(buff_mapped_data);
		return -1;
	}

	/*
	 * check if COMMITTED_NVRAM_FILE is empty? if so, load the nvram settings as the initial
	 * data from USER_NVRAM_FILE_NAME to COMMITTED_NVRAM_FILE.
	 */
	staged_raw_execute(commit_nvf_si, load_nvf, NULL);

	/* this is the private data we have to pass into filter_print_nvram() */
	pd = malloc(sizeof(struct priv_data));
	if (pd != NULL)
	{
		/* contain the parsed nvram data from step1 */
		pd->mapped_data = (void*) mapped_jlist;
		pd->fp = NULL;

		staged_dump(commit_nvf_si, &filter_print_nvram, (void*) pd);

		free(pd);
	}
	staged_free(commit_nvf_si);
	json_object_put(mapped_jlist);
	free(buff_mapped_data);

	/* 3. Dump out NVRAM configurations in kernel */
	ret = nvram_kdump();

	return ret;
}

int nvram_kdump(void)
{
	int ret = -1;

	/* print out all of the kernel nvrams */
	printf("\n/---------------------------------/\n");
	printf("/|      KernelSpace NVRAMs       |/\n");
	printf("/---------------------------------/\n");
	ret = kernel_nvrams_dump(NULL);

	return ret;
}

/*
 * write nvram to RB-tree without saving to staged list
 */
int nvram_kset(const char *name, const char *value)
{
	int ret = -1;

	if (name == NULL)
	{
		log_error("Invalid parameter!");
		return ret;
	}

	/* write to RB-tree in kernel */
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
	/* retrieve from RB-tree in kernel */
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

int nvram_kcommit(void)
{
	int ret = -1;

	/* get all of the kernel nvrams and dump to kernel nvram file */
	if (nvram_file_init(KERNEL_NVRAM_FILE_NAME) == 0)
	{
		ret = nvram_file_save_raw(kernel_nvrams_save, NULL);
		nvram_file_deinit();
	}

	return ret;
}

extern char* __progname;

void __attribute__ ((constructor))
_libnvram_init(void)
{
	pthread_mutexattr_t attr;

	/* initialize the mutex */
	if (pthread_mutexattr_init(&attr))
		exit(-1);

	pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
	pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_INHERIT);

	if (pthread_mutex_init(&nvram_op_mutex, &attr))
		exit(-2);

	pthread_mutexattr_destroy(&attr);

	if (nvram_netlink_init() != 0)
		printf("%s: pid %d %s failed!\n", __progname, getpid(), __FUNCTION__);
}

void __attribute__ ((destructor))
_libnvram_fini(void)
{
	nvram_netlink_deinit();
	pthread_mutex_destroy(&nvram_op_mutex);
}
