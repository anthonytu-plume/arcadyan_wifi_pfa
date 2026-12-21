/***********************************************************************
 * <:copyright-BRCM:2010:DUAL/GPL:standard
 * 
 *    Copyright (c) 2010 Broadcom 
 *    All Rights Reserved
 * 
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 * 
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 * 
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 *
 * gptswap - swap the GPT partition-entry "name" field between pairs of
 * named partitions on a block device.
 *
 * This file is a derivative work ported from the SWUpdate project's
 * "gptswap" script handler (gpt_swap_partition() and helpers in
 * handlers/diskpart_handler.c):
 *
 *    (C) Copyright 2019
 *    Stefano Babic, stefano.babic@swupdate.org.
 *    SPDX-License-Identifier: GPL-2.0-only
 *
 * Consistent with that upstream license, this file is licensed in its
 * entirety under GPL-2.0-only; no dual-license/proprietary option and
 * no linking exception apply.
 *
 * Ported with the assistance of an AI coding agent (Claude Code,
 * Anthropic; model: Claude Sonnet 5).
************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdbool.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <linux/fs.h>
#include <libfdisk/libfdisk.h>

#define GPTSWAP_ERROR(fmt, ...) fprintf(stderr, "gptswap: error: " fmt "\n", ##__VA_ARGS__)
#define GPTSWAP_WARN(fmt, ...)  fprintf(stderr, "gptswap: warning: " fmt "\n", ##__VA_ARGS__)

/* Enable this if partitions to be swapped and the target device are unmounted. 
 * This will case the kernel to pickup the partition changed immediately rather
 * than requiring a reboot
 */
#define GPTSWAP_REREAD_PARTTABLE	0

enum {
	EXIT_USAGE_ERROR = 1,
	EXIT_DEVICE_ERROR = 2,
};

struct name_pair {
	char *name1;
	char *name2;
};

static void usage(const char *progname)
{
	fprintf(stderr,
		"Usage: %s [-f|--force] [--strict] <device> name1,name2 [name3,name4 ...]\n"
		"\n"
		"Swap the GPT partition name between each given pair of partitions.\n"
		"\n"
		"  -f, --force  proceed even if the device is in use or already locked\n"
		"  --strict     fail a pair if either partition is missing, instead of\n"
		"               renaming the one that does exist to the missing name\n",
		progname);
}

static int parse_pair(char *arg, struct name_pair *pair)
{
	char *comma = strchr(arg, ',');

	if (!comma || strchr(comma + 1, ','))
		return -1;

	*comma = '\0';
	if (!arg[0] || !comma[1])
		return -1;

	pair->name1 = arg;
	pair->name2 = comma + 1;

	return 0;
}

static struct fdisk_partition *find_partition_by_name(struct fdisk_table *tb, const char *name)
{
	struct fdisk_partition *pa = NULL;
	struct fdisk_partition *ipa = NULL;
	struct fdisk_iter *itr;
	const char *iname;

	itr = fdisk_new_iter(FDISK_ITER_FORWARD);
	if (!itr)
		return NULL;

	while (!fdisk_table_next_partition(tb, itr, &ipa)) {
		iname = fdisk_partition_get_name(ipa);
		if (iname && !strcmp(iname, name)) {
			pa = ipa;
			break;
		}
	}

	fdisk_free_iter(itr);

	return pa;
}

static int swap_partition_names(struct fdisk_context *cxt, struct fdisk_table *tb,
				 const char *name1, const char *name2,
				 bool strict, bool *dirty)
{
	struct fdisk_partition *pa1, *pa2;
	int ret;

	pa1 = find_partition_by_name(tb, name1);
	pa2 = find_partition_by_name(tb, name2);

	if (!pa1 && !pa2) {
		GPTSWAP_ERROR("can't find partition %s or %s", name1, name2);
		return -1;
	}

	if (!pa1 || !pa2) {
		const char *missing = pa1 ? name2 : name1;
		const char *found_name = pa1 ? name1 : name2;
		struct fdisk_partition *found = pa1 ? pa1 : pa2;

		if (strict) {
			GPTSWAP_ERROR("can't find partition %s", missing);
			return -1;
		}

		GPTSWAP_WARN("partition %s not found, renaming %s to %s instead of swapping",
			      missing, found_name, missing);

		ret = fdisk_partition_set_name(found, missing);
		if (ret)
			return ret;

		ret = fdisk_set_partition(cxt, fdisk_partition_get_partno(found), found);
		if (ret)
			return ret;

		*dirty = true;

		return 0;
	}

	ret = fdisk_partition_set_name(pa1, name2);
	if (ret)
		return ret;

	ret = fdisk_partition_set_name(pa2, name1);
	if (ret)
		return ret;

	ret = fdisk_set_partition(cxt, fdisk_partition_get_partno(pa1), pa1);
	if (ret)
		return ret;

	ret = fdisk_set_partition(cxt, fdisk_partition_get_partno(pa2), pa2);
	if (ret)
		return ret;

	*dirty = true;

	return 0;
}

static int blkdev_lock(struct fdisk_context *cxt, bool force)
{
	if (fdisk_device_is_used(cxt)) {
		if (force) {
			GPTSWAP_WARN("%s: device is in use, force set", fdisk_get_devname(cxt));
		} else {
			GPTSWAP_ERROR("%s: device is in use", fdisk_get_devname(cxt));
			return -EBUSY;
		}
	}

	if (!fdisk_is_readonly(cxt) && flock(fdisk_get_devfd(cxt), LOCK_EX)) {
		if (force) {
			GPTSWAP_WARN("%s: failed to get lock, force set", fdisk_get_devname(cxt));
		} else {
			GPTSWAP_ERROR("%s: failed to get lock", fdisk_get_devname(cxt));
			return -EBUSY;
		}
	}

	return 0;
}

#if GPTSWAP_REREAD_PARTTABLE
static int reread_partition_table(const char *device)
{
	int fd, ret;

	fd = open(device, O_RDONLY);
	if (fd < 0) {
		GPTSWAP_ERROR("device %s can't be opened", device);
		return -1;
	}

	ret = ioctl(fd, BLKRRPART, NULL);
	if (ret < 0)
		GPTSWAP_ERROR("scan cannot be done on device %s", device);

	close(fd);

	return ret;
}
#endif

int main(int argc, char *argv[])
{
	const char *progname = argv[0];
	const char *device;
	struct fdisk_context *cxt = NULL;
	struct fdisk_table *tb = NULL;
	struct name_pair *pairs = NULL;
	char *path;
	bool force = false;
	bool strict = false;
	bool dirty = false;
	int npairs, i, argi = 1, ret, exitcode = EXIT_SUCCESS;

	while (argi < argc && argv[argi][0] == '-') {
		if (!strcmp(argv[argi], "-f") || !strcmp(argv[argi], "--force")) {
			force = true;
		} else if (!strcmp(argv[argi], "--strict")) {
			strict = true;
		} else {
			usage(progname);
			return EXIT_USAGE_ERROR;
		}
		argi++;
	}

	if (argc - argi < 2) {
		usage(progname);
		return EXIT_USAGE_ERROR;
	}

	device = argv[argi++];
	npairs = argc - argi;

	pairs = calloc(npairs, sizeof(*pairs));
	if (!pairs) {
		GPTSWAP_ERROR("out of memory");
		return EXIT_USAGE_ERROR;
	}

	for (i = 0; i < npairs; i++) {
		if (parse_pair(argv[argi + i], &pairs[i])) {
			GPTSWAP_ERROR("invalid partition pair '%s', expected name1,name2", argv[argi + i]);
			usage(progname);
			free(pairs);
			return EXIT_USAGE_ERROR;
		}
	}

	cxt = fdisk_new_context();
	if (!cxt) {
		GPTSWAP_ERROR("failed to allocate libfdisk context");
		free(pairs);
		return EXIT_DEVICE_ERROR;
	}

	ret = fdisk_disable_dialogs(cxt, 1);
	if (ret) {
		GPTSWAP_ERROR("failed to disable dialogs");
		exitcode = EXIT_DEVICE_ERROR;
		goto out;
	}

	path = realpath(device, NULL);
	if (!path)
		path = strdup(device);

	ret = fdisk_assign_device(cxt, path, 0);
	free(path);
	if (ret < 0) {
		GPTSWAP_ERROR("device %s cannot be opened: %s", device, strerror(-ret));
		exitcode = EXIT_DEVICE_ERROR;
		goto out;
	}

	if (!fdisk_has_label(cxt)) {
		GPTSWAP_ERROR("%s does not contain a recognized partition table", device);
		exitcode = EXIT_DEVICE_ERROR;
		goto out_deassign;
	}

	tb = fdisk_new_table();
	if (!tb || fdisk_get_partitions(cxt, &tb)) {
		GPTSWAP_ERROR("failed to read partition table of %s", device);
		exitcode = EXIT_DEVICE_ERROR;
		goto out_table;
	}

	for (i = 0; i < npairs; i++) {
		if (swap_partition_names(cxt, tb, pairs[i].name1, pairs[i].name2, strict, &dirty)) {
			GPTSWAP_ERROR("can't swap %s and %s", pairs[i].name1, pairs[i].name2);
			exitcode = EXIT_DEVICE_ERROR;
			break;
		}
	}

	if (dirty && exitcode == EXIT_SUCCESS) {
		ret = blkdev_lock(cxt, force);
		if (ret) {
			exitcode = EXIT_DEVICE_ERROR;
			goto out_table;
		}

		ret = fdisk_write_disklabel(cxt);
		if (ret) {
			GPTSWAP_ERROR("partition table cannot be written on disk");
			exitcode = EXIT_DEVICE_ERROR;
			goto out_table;
		}
	}

out_table:
	fdisk_unref_table(tb);

out_deassign:
	fdisk_deassign_device(cxt, 0);

out:
	fdisk_unref_context(cxt);
	free(pairs);

#if GPTSWAP_REREAD_PARTTABLE
	/* Re-read the partition table so the kernel does not access stale
	 * partitions before it is ready. This will definitely fail if any
	 * partition on the flash device is mounted.
	 */
	reread_partition_table(device);
#else
	/* Kernel is working with a stale partition table. Reboot is required */
	GPTSWAP_WARN("partition table updated, reboot required");
#endif

	return exitcode;
}
