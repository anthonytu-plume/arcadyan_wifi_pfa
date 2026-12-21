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

#include <string.h>
#include <bcmnvram.h>
#include "cms_msg.h"
#include "cms_util.h"
#include "cms_mdm.h"
#include "nvram_debug.h"
#include "wlmdm_lib.h"
#include "nvram_common.h"
#include "nvram_file.h"
#include "nvram_hash.h"
#include "staged.h"
#include "nvram_api.h"
#include "nvram_netlink.h"
#include "bcm_retcodes.h"
#include "bcm_ulog.h"
#include "nvram_remote.h"

#define NVRAM_LOCK_TIMEOUT 3000 // ms
#define PRE_COMMIT_NVRAM_FILE "/tmp/prec_nvf_staged"
#define CMS_MSG_TIMEOUT 1000 // ms


pthread_mutex_t nvram_op_mutex;
#define nvram_op_unlock() pthread_mutex_unlock(&nvram_op_mutex)
#define nvram_op_lock()   pthread_mutex_lock(&nvram_op_mutex)

static void *msgHandle = NULL;
static UBOOL8 cmsInitHere = FALSE;

#ifdef BUILD_DISTRIBUTED_MDM
#define _cms_init __cms_dmdm_init
static int __cms_dmdm_init(CmsEntityId eid);
#else
#define _cms_init __cms_classic_init
static int __cms_classic_init(CmsEntityId eid);
#endif

static char *_nvram_get(const char *name, UBOOL8 use_hash);
static char *_nvram_kget(const char *name, UBOOL8 use_hash);
static int _cms_destroy();


// isNvramCmd  0: libnvram is linked with some app, use EID_WLNVRAM_LIB
//             1: nvram is running as a standalone app, use EID_WLNVRAM
int isNvramCmd = 0;
#define NVRAM_EID (isNvramCmd ? EID_WLNVRAM : EID_WLNVRAM_LIB)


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

static int kernel_nvrams_dump(void *to_where)
{
	int ret = -1;
	char *buf, *entry;

	buf = calloc(MAX_NVRAM_SPACE, sizeof(char));
	if (!buf) {
		log_error("Could not allocate memory");
		return ret;
	}

	/* get whole nvrams from RB-tree */
	if ((ret = common_nvram_kernel_getall(buf, MAX_NVRAM_SPACE)) == 0)
	{
		for (entry = buf; *entry; entry += strlen(entry) + 1)
		{
			/* each entry is a formatted nvram data like "nvname=value" */
			print_nvram_entry(entry, to_where);
		}
	}
	free(buf);
	return ret;
}

static int kernel_nvrams_save(const FILE *fp, void *data __attribute__ ((unused)))
{
	return kernel_nvrams_dump((void*) fp);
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

/*
 * Thin wrapper: init CMS + wlmdm, run the conv-layer migration, then
 * release the operation lock.  Intended to be called exactly once per boot.
 */
int nvram_migrate(void)
{
	int ret = -1;

	if (_cms_init(NVRAM_EID) == 0)
	{
		if (WLMDM_OK == wlmdm_init())
		{
			ret = (wlmdm_nvram_migrate() == WLMDM_OK) ? 0 : -1;
		}
		nvram_op_unlock();
	}
	return ret;
}

int nvram_commit(void)
{
	int ret = -1;

	if (nvram_remote_need())
	{
		nvram_op_lock();
		ret = nvram_remote_commit();
		nvram_op_unlock();
	}
	else
	{
		if (_cms_init(NVRAM_EID) == 0)
		{
			if (WLMDM_OK == wlmdm_init())
			{
				wlmdm_nvram_commit();
				nvram_count_clear();
				ret = 0;
			}
			nvram_op_unlock();
		}
	}
#ifdef KERNEL_NVRAM_AUTO_SET
	ret = nvram_kcommit();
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
	int ret = -1;
	char value[MAX_NVRAM_VALUE_SIZE] = {0};
	char *result = NULL;

#ifdef KERNEL_NVRAM_AUTO_SET
	if (match_kernel_nvram(name) == 1)
	{
		return _nvram_kget(name, use_hash);
	}
#endif
	if (nvram_remote_need())
	{
		nvram_op_lock();
		ret = nvram_remote_get(name, (char *)&value, sizeof(value));
		nvram_op_unlock();
	}
	else
	{
		if (_cms_init(NVRAM_EID) == 0)
		{
			if (WLMDM_OK != wlmdm_init())
			{
				nvram_op_unlock();
				return NULL;
			}
			ret = (wlmdm_nvram_get(name, (char *)&value, sizeof(value)) == WLMDM_OK)
				 ? 0 : -1;
			nvram_op_unlock();
			bcmuLog_notice("wlmdm_nvram_get %s, ret=%d", name, ret);
		}
	}

	if (ret == 0)
	{
		if (use_hash)
		{
			nvram_op_lock();
			result = nvram_hash_get(name);
			if ((result == NULL) || (strcmp(result, (char *)&value) != 0))
			{
				nvram_hash_update(name, (char *)&value);
				result = nvram_hash_get(name);
			}
			nvram_op_unlock();
		}
		else
		{
			result = strdup((char *)&value);
		}
	}
	else
	{
		result = NULL;
	}

	return result;
}

char *nvram_get_bitflag(const char *name, const int bit)
{
	return common_nvram_get_bitflag(name, bit);
}

int nvram_set_bitflag(const char *name, const int bit, const int value)
{
	nvram_count();
	return common_nvram_set_bitflag(name, bit, value);
}

int _nvram_set(const char *name, const char *value)
{
	int ret = -1;

#ifdef KERNEL_NVRAM_AUTO_SET
	if (match_kernel_nvram(name) == 1)
	{
		return nvram_kset(name, value);
	}
#endif

	if (nvram_remote_need())
	{
		nvram_op_lock();
		ret = nvram_remote_set(name, value);
		nvram_op_unlock();
	}
	else
	{
		if (_cms_init(NVRAM_EID) == 0)
		{
			if (WLMDM_OK == wlmdm_init())
			{
				if (WLMDM_OK == wlmdm_nvram_set(name, value))
				{
					nvram_count();
					ret = 0;
				}
				bcmuLog_notice("wlmdm_nvram_set %s, ret=%d", name, ret);
			}
			nvram_op_unlock();
		}
	}
	return ret;
}

int _nvram_set_multi(const nvram_tuple_t *tuples, int count)
{
	int ret = 0;
	int i;
#ifdef KERNEL_NVRAM_AUTO_SET
	int staged_count = 0;
	staged_tuple_t *staged_tuples = NULL;
	int *is_kernel_nvram = NULL;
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

	if (nvram_remote_need())
	{
		nvram_op_lock();
		for (i = 0; i < count; i++) {
#ifdef KERNEL_NVRAM_AUTO_SET
			if (is_kernel_nvram[i])
				continue;
#endif
			if (nvram_remote_set(tuples[i].name, tuples[i].value) != 0)
				ret = -1;
		}
		nvram_op_unlock();
	}
	else
	{
#ifdef KERNEL_NVRAM_AUTO_SET
		staged_tuples = malloc(count * sizeof(staged_tuple_t));
		if (!staged_tuples) {
			free(is_kernel_nvram);
			return -1;
		}

		for (i = 0; i < count; i++) {
			if (is_kernel_nvram[i])
				continue;
			staged_tuples[staged_count].name = tuples[i].name;
			staged_tuples[staged_count].value = tuples[i].value;
			staged_count++;
		}

		if (staged_count > 0)
		{
			if (_cms_init(NVRAM_EID) == 0)
			{
				if (WLMDM_OK == wlmdm_init())
				{
					if (WLMDM_OK == wlmdm_nvram_set_multi(
						staged_tuples, staged_count)) {
						for (i = 0; i < staged_count; i++) {
							nvram_count();
						}
					} else {
						ret = -1;
					}
					bcmuLog_notice("wlmdm_nvram_set_multi, count=%d, ret=%d",
							staged_count, ret);
				}
				else
				{
					ret = -1;
				}
				nvram_op_unlock();
			}
			else
			{
				ret = -1;
			}
		}
		free(staged_tuples);
#else
		if (_cms_init(NVRAM_EID) == 0)
		{
			if (WLMDM_OK == wlmdm_init())
			{
				if (WLMDM_OK == wlmdm_nvram_set_multi(
							(const staged_tuple_t *)tuples,
							count)) {
					for (i = 0; i < count; i++) {
						nvram_count();
					}
				} else {
					ret = -1;
				}
				bcmuLog_notice("wlmdm_nvram_set_multi, count=%d, ret=%d",
						count, ret);
			}
			else
			{
				ret = -1;
			}
			nvram_op_unlock();
		}
		else
		{
			ret = -1;
		}
#endif /* KERNEL_NVRAM_AUTO_SET */
	}

#ifdef KERNEL_NVRAM_AUTO_SET
	if (is_kernel_nvram) {
		free(is_kernel_nvram);
	}
#endif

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

#if !defined(CUSTOMER_BUILD) && !defined(BASESHELL_BUILD)
int nvram_pending(void)
{
	int ret = -1;
	UBOOL8 pending;

	if (_cms_init(NVRAM_EID) == 0)
	{
		if (WLMDM_OK == wlmdm_init())
		{
			if (WLMDM_OK == wlmdm_nvram_pending(&pending))
			{
				ret = pending ? 1 : 0;
			}
		}
		nvram_op_unlock();
	}
	return ret;
}
#endif /* !CUSTOMER_BUILD && !BASESHELL_BUILD */

int nvram_dump(void)
{
	int ret = -1;

	if (_cms_init(NVRAM_EID) == 0)
	{
		if (WLMDM_OK == wlmdm_init())
		{
			printf("/---------------------------------/\n");
			printf("/|       UserSpace NVRAMs        |/\n");
			printf("/---------------------------------/\n");
			wlmdm_nvram_dump();
			ret = 0;
		}
		nvram_op_unlock();
	}

	/* print out all of the kernel nvrams */
	ret =  nvram_kdump();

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

int nvram_ugetall(char *buf, int count)
{
	int ret = -1;

	if (_cms_init(NVRAM_EID) == 0)
	{
		if (WLMDM_OK == wlmdm_init())
		{
			wlmdm_nvram_getall(buf, (size_t) count);
			ret = 0;
		}
		nvram_op_unlock();
	}

	return ret;
}

int nvram_getall(char *buf, int count)
{
	int ret = -1;

	if (_cms_init(NVRAM_EID) == 0)
	{
		if (WLMDM_OK == wlmdm_init())
		{
			wlmdm_nvram_getall(buf, (size_t) count);
			ret = 0;
		}
		nvram_op_unlock();
	}

	/* get all of the kernel nvrams and copy it to buf */
	{
		FILE *stream = NULL;
		size_t buff_size;
		char *buff_ptr = NULL;

		stream = open_memstream(&buff_ptr, &buff_size);
		if (stream == NULL)
		{
			log_error("open_memstream() error!!");
			return -1;
		}

		ret = kernel_nvrams_dump((void*) stream);

		fflush(stream);
		fclose(stream);

		if (ret == 0)
		{
			int size_used = strlen(buf);
			int size_remain = count - size_used - 1;

			if (size_remain > 0) {
				size_t copy_size = (buff_size > (size_t)size_remain) ?
					(size_t)size_remain : buff_size;
				strncat(buf, buff_ptr, copy_size);
			}
		}
		free(buff_ptr);
	}
	return ret;
}

int nvram_unset(const char *name)
{
	int ret = -1;

#ifdef KERNEL_NVRAM_AUTO_SET
	if (match_kernel_nvram(name) == 1)
	{
		return nvram_kunset(name);
	}
#endif

	if (nvram_remote_need())
	{
		nvram_op_lock();
		ret = nvram_remote_unset(name);
		nvram_op_unlock();
	}
	else
	{
		if (_cms_init(NVRAM_EID) == 0)
		{
			if (WLMDM_OK == wlmdm_init())
			{
				ret = (wlmdm_nvram_unset(name) == WLMDM_OK) ? 0 : -1;
			}
			nvram_op_unlock();
		}
	}
	return ret;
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

	/* retrieve from RB-tree in kernel */
	ret = common_nvram_kernel_get(name, (char *)&value, sizeof(value));

	if (ret == 0)
	{
		if (use_hash)
		{
			nvram_op_lock();
			result = nvram_hash_get(name);
			if ((result == NULL) || (strcmp(result, (char *)&value) != 0))
			{
				nvram_hash_update(name, (char *)&value);
				result = nvram_hash_get(name);
			}
			nvram_op_unlock();
		}
		else
		{
			result = strdup((char *)&value);
		}
	}

	return result;
}

int nvram_kset(const char *name, const char *value)
{
	int ret = -1;

	if (name == NULL)
	{
		log_error("Invalid parameter!");
		return ret;
	}

	/* write to RB-tree in kernel */
	ret = common_nvram_kernel_set(name, value);

	return ret;
}

int nvram_kunset(const char *name)
{
	return nvram_kset(name, NULL);
}

#ifdef BUILD_DISTRIBUTED_MDM
static BcmRet getShmId(void *msgHandle, SINT32 *shmId)
{
	UINT32 timeoutMs = CMS_MSG_TIMEOUT;
	CmsMsgHeader msg = EMPTY_MSG_HEADER;
	CmsMsgHeader *reply = NULL;
	CmsRet ret;

	// msg.src expects the specificEid, which is returned by getHandleEid
	msg.src = cmsMsg_getHandleEid(msgHandle);
	// Traditionally, this was sent to SMD.  In Distributed MDM, it will be
	// handled by the bus manager(*_md).
	msg.dst = EID_SMD;
	msg.type = CMS_MSG_GET_SHMID;
	msg.flags_request = 1;

	ret = cmsMsg_sendAndGetReplyBufWithTimeout(msgHandle, &msg, &reply, timeoutMs);
	if (ret != CMSRET_SUCCESS)
	{
		bcmuLog_error("could not get shmId from smd (ret=%d)", ret);
		return ret;
	}

	*shmId = (SINT32)(reply->wordData);
	CMSMEM_FREE_BUF_AND_NULL_PTR(reply);
	bcmuLog_debug("got smdId=%d", *shmId);
	return BCMRET_SUCCESS;
}

static BcmRet initDMdm(void *msgHandle, SINT32 *shmId, SINT32 keyOffset, void *shmAttachAddr)
{
	MdmInitConfig mdmConfig;
	BcmRet ret;

	memset(&mdmConfig, 0, sizeof(MdmInitConfig));
	// Because we are attaching to existing MDM, we can leave most of the
	// mdmConfig empty(except keyoffset)
	mdmConfig.shmAttachAddr = shmAttachAddr;
	mdmConfig.lockKeyOffset = keyOffset;
	// mdmConfig.eid expects the generic EID.
	mdmConfig.eid = cmsMsg_getHandleGenericEid(msgHandle);
	ret = cmsMdm_initWithConfig(&mdmConfig, msgHandle, shmId);
	if (ret != BCMRET_SUCCESS)
	{
		bcmuLog_error("MdmInit failed, ret=%d", ret);
		return ret;
	}

	bcmuLog_debug("attached to mdm at %p (shmId=%d)", shmAttachAddr, *shmId);
	return ret;
}


static int __cms_dmdm_init(CmsEntityId eid)
{
	SINT32 shmId = 0;
	BcmRet cret = BCMRET_SUCCESS;

	nvram_op_lock();
	if (cmsInitHere == TRUE)
	{
		return 0;
	}

	if (!cmsFil_isFilePresent(WIFI_MSG_BUS) || cmsFil_isFilePresent(SMD_SHUTDOWN_IN_PROGRESS))
	{
		nvram_op_unlock();
		return -1;
	}

	if (!cmsMdm_isInitialized())
	{
		if ((cmsMsg_initOnBus(eid, EIF_MULTIPLE_INSTANCES, WIFI_MSG_BUS, &msgHandle)) !=
			CMSRET_SUCCESS)
		{
			log_error("Failed to initialize cms message!");
			nvram_op_unlock();
			return -1;
		}

		if ((cret = getShmId(msgHandle, &shmId)) != BCMRET_SUCCESS)
		{
			log_error("getShmId failed, cret=%d", cret);
			cmsMsg_cleanup(&msgHandle);
			nvram_op_unlock();
			return -1;
		}

		log_debug("#### shmId=%d ####\n", shmId);
		if (shmId == UNINITIALIZED_SHM_ID)
		{
			log_error("shared memory is unintialized!");
			cmsMsg_cleanup(&msgHandle);
			nvram_op_unlock();
			return -1;
		}

		if ((cret = initDMdm(msgHandle, &shmId, WIFI_KEY_OFFSET,
				(void *)MDM_SHM_ATTACH_ADDR_WIFI)) != BCMRET_SUCCESS)
		{
			log_error("initMdm failed, cret=%d", cret);
			cmsMsg_cleanup(&msgHandle);
			nvram_op_unlock();
			return -1;
		}
		cmsInitHere = TRUE;
	}
	return 0;
}
#else
static int __cms_classic_init(CmsEntityId eid)
{
	int shmId = 0;
	CmsRet cret = CMSRET_SUCCESS;

	nvram_op_lock();
	if (cmsInitHere == TRUE)
	{
		return 0;
	}

	if (FALSE == cmsMsg_isServiceReady())
	{
		nvram_op_unlock();
		return -1;
	}

	if (TRUE == cmsFil_isFilePresent(SMD_SHUTDOWN_IN_PROGRESS))
	{
		nvram_op_unlock();
		return -1;
	}

	if (!cmsMdm_isInitialized())
	{
		if ((cret = cmsMsg_initWithFlags(eid, EIF_MULTIPLE_INSTANCES, &msgHandle)) !=
			CMSRET_SUCCESS)
		{
			nvram_op_unlock();
			return -1;
		}

		if ((cret = cmsMdm_initWithAcc(eid, 0x1, msgHandle, &shmId)) != CMSRET_SUCCESS)
		{
			log_error("cmsMdm_init failed, cret=%d", cret);
			cmsMsg_cleanup(&msgHandle);
			nvram_op_unlock();
			return -1;
		}
		cmsInitHere = TRUE;
	}
	return 0;
}

#endif /* BUILD_DISTRIBUTED_MDM */

static int _cms_destroy()
{
	if (cmsInitHere == TRUE)
	{
		cmsMdm_cleanup();
		cmsMsg_cleanup(&msgHandle);
		cmsInitHere = FALSE;
	}
	return 0;
}

extern char* __progname;

void __attribute__ ((constructor))
_libnvram_init(void)
{
	pthread_mutexattr_t attr;

	/* initialize the mutex */
	if (pthread_mutexattr_init(&attr)) {
		printf("%s: pid %d pthread_mutexattr_init failed!\n", __progname, getpid());
		exit(-1);
	}

	pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
	pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_INHERIT);

	if (pthread_mutex_init(&nvram_op_mutex, &attr)) {
		pthread_mutexattr_destroy(&attr);
		printf("%s: pid %d pthread_mutex_init failed!\n", __progname, getpid());
		exit(-2);
	}

	pthread_mutexattr_destroy(&attr);

	if (nvram_netlink_init() != 0) {
		printf("%s: pid %d %s failed!\n", __progname, getpid(), __FUNCTION__);
		pthread_mutex_destroy(&nvram_op_mutex);
		exit(-3);
	}

	if (FALSE == nvram_hash_init()) {
		printf("%s: pid %d nvram_hash_init failed!\n", __progname, getpid());
		nvram_netlink_deinit();
		pthread_mutex_destroy(&nvram_op_mutex);
		exit(-4);
	}
}

void __attribute__ ((destructor))
_libnvram_fini(void)
{
	/* Clean up CMS resources if initialized */
	_cms_destroy();
	nvram_hash_destroy();
	nvram_netlink_deinit();
	pthread_mutex_destroy(&nvram_op_mutex);
}
