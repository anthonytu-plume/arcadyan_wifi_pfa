/***********************************************************************
 *
 *  Copyright (c) 2023  Broadcom Corporation
 *  All Rights Reserved
 *
<:label-BRCM:2023:proprietary:standard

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

#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/types.h>
#include <linux/fs.h>
#include <linux/bcm_log.h>
#include <linux/module.h>
#include <linux/version.h>

#include "fsaux.h"


#define READ_FILE_SIZE_LIMIT (8 * 1024)

int read_file(char *dir_path, char *file_name, uint8_t *data, uint32_t data_size, uint32_t *data_read)
{
	struct file *file;
	loff_t pos;
	char *path;
	int rc;

	if (dir_path) {
		path = kasprintf(GFP_KERNEL, "%s/%s", dir_path, file_name);
	} else {
		path = file_name;
	}

	if (!path) {
		return (-ENOMEM);
	}

	rc = (-ENOENT);
	file = filp_open(path, O_RDONLY, 0);
	if (!IS_ERR(file) && (S_ISREG(file_inode(file)->i_mode) && (file->f_mode & FMODE_CAN_READ))) {
		pos = 0;
		*data_read = 0;
		rc = kernel_read(file, data, data_size, &pos);
		if (rc < 0) {
			BCM_LOG_ERROR(BCM_LOG_ID_BP3, "Failed to read %s file", path);
		} else {
			*data_read = pos;
		}
		filp_close(file, NULL);
	} else {
		BCM_LOG_ERROR(BCM_LOG_ID_BP3, "Failed to open %s file", path);
		if (!IS_ERR(file)) {
			filp_close(file, NULL);
		}
	}

	if (dir_path) {
		kfree(path);
	}

	return (rc < 0) ? rc : 0;
}

int write_file(char *dir_path, char *file_name, uint8_t *data, uint32_t data_size)
{
	struct file *file;
	loff_t pos;
	char *path;
	int rc;

	path = kasprintf(GFP_KERNEL, "%s/%s", dir_path, file_name);
	if (!path) {
		return (-ENOMEM);
	}

	rc = (-ENOENT);
	file = filp_open(path, O_WRONLY | O_CREAT, 0600);
	if (!IS_ERR(file) && (file->f_mode & FMODE_CAN_WRITE)) {
		pos = 0;
		rc = kernel_write(file, data, data_size, &pos);
		if (rc < 0) {
			BCM_LOG_ERROR(BCM_LOG_ID_BP3, "Failed to write %s file", path);
		} else {
			vfs_fsync(file, 1);
		}
		filp_close(file, NULL);
	} else {
		BCM_LOG_ERROR(BCM_LOG_ID_BP3, "Failed to create %s file", path);
	}

	kfree(path);

	return (rc < 0) ? rc : 0;
}

struct dir_entry_context {
	char *dir_path;
	struct dir_context ctx;
	data_consumer consumer_cb;
	void *consumer_ctx;
};

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 1, 0)
static bool __read_actor(struct dir_context *ctx, const char *name, int namelen, 
	loff_t offset, u64 ino, unsigned int d_type)
#else
static int __read_actor(struct dir_context *ctx, const char *name, int namelen, 
	loff_t offset, u64 ino, unsigned int d_type)
#endif
{
	int rc;
	struct dir_entry_context *entry_ctx = container_of(ctx, struct dir_entry_context, ctx);
	uint8_t *data;
	struct file *file;
	loff_t pos;
	char *path;

	data = kzalloc(READ_FILE_SIZE_LIMIT, GFP_KERNEL);
	if (!data) {
		BCM_LOG_ERROR(BCM_LOG_ID_BP3, "Cannot allocate buffer for read");
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 1, 0)
		return false;  /* false stops iteration, but this is error case */
#else
		return (-ENOMEM);
#endif
	}

	path = kasprintf(GFP_KERNEL, "%s/%s", entry_ctx->dir_path, name);
	if (!path) {
		kfree(data);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 1, 0)
		return false;  /* false stops iteration, but this is error case */
#else
		return (-ENOMEM);
#endif
	}

	file = filp_open(path, O_RDONLY, 0);
	if (!IS_ERR(file) && (S_ISREG(file_inode(file)->i_mode) && (file->f_mode & FMODE_CAN_READ))) {
		pos = 0;
		rc = kernel_read(file, data, READ_FILE_SIZE_LIMIT, &pos);
		if (rc < 0) {
			BCM_LOG_ERROR(BCM_LOG_ID_BP3, "Failed to read %s file", path);
		} else {
			entry_ctx->consumer_cb(entry_ctx->consumer_ctx, 0, data, pos);
		}
	}

	if (!IS_ERR(file)) {
		filp_close(file, NULL);
	}

	kfree(data);
	kfree(path);

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 1, 0)
	/* Return true to continue iteration for next file in kernel 6.1+ */
	return true;
#else
	/* Return 0 to continue iteration for next file in older kernels */
	return 0;
#endif
}

int traverse_dir_read_files_iteratively(char *dir_path, data_consumer cb, void *consumer_ctx)
{
	int rc;
	struct file *dir = 0;
	struct dir_entry_context entry_ctx = {
		.consumer_ctx = consumer_ctx,
		.ctx.actor = __read_actor,
		.consumer_cb = cb,
		.dir_path = dir_path
	};

	dir = filp_open(dir_path, O_RDONLY, 0);
	if (IS_ERR(dir)) {
		BCM_LOG_ERROR(BCM_LOG_ID_BP3, "Cannot open %s directory", dir_path);
		return (-ENOENT);
	}

	rc = iterate_dir(dir, &entry_ctx.ctx);

	filp_close(dir, NULL);

	return rc;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 13, 0)
MODULE_IMPORT_NS("VFS_internal_I_am_really_a_filesystem_and_am_NOT_a_driver");
#elif LINUX_VERSION_CODE >= KERNEL_VERSION(5, 10, 0)
MODULE_IMPORT_NS(VFS_internal_I_am_really_a_filesystem_and_am_NOT_a_driver);
#endif
