// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2022 Philippe Reynes <philippe.reynes@softathome.com>
 */
#include <prpl/prpl_boot_mmc.h>
#include <part.h>

/**
 * board_read_firmware_emmc() - Read firmware from a GPT partition
 * @volume: Name of the GPT partition to read from
 * @buf: Buffer to store the read data
 *
 * Reads the entire content of a GPT partition identified by name into
 * the provided buffer. Uses the block device interface configured via
 * CONFIG_PRPL_BOOT_MMC_IFNAME and CONFIG_PRPL_BOOT_MMC_DEVICE.
 *
 * The function performs the following steps:
 * 1. Retrieves the block device descriptor
 * 2. Looks up the partition by name in the GPT table
 * 3. Reads all blocks from the partition into the buffer
 *
 * Return: 0 on success, negative error code on failure
 */
int board_read_firmware_emmc(const char *volume, char *buf)
{
	char *ifname = CONFIG_PRPL_BOOT_MMC_IFNAME;
	int dev = CONFIG_PRPL_BOOT_MMC_DEVICE;
	struct blk_desc *blk_dev_desc;
	struct disk_partition part;
	ulong numread;
	int err, ret = -1;

	/*
	 * look for block device
	 */
	blk_dev_desc = blk_get_dev(ifname, dev);
	if (!blk_dev_desc) {
		printf("Cannot find block device for %s:%d\n", ifname, dev);
		goto out;
	}

	/*
	 * read gpt table
	 */
	err = part_get_info_by_name(blk_dev_desc, volume, &part);
	if (err < 0) {
		printf("Cannot find partition %s (err = %d)\n", volume, err);
		goto out;
	}

	/*
	 * read partition on mmc
	 */
	numread = blk_dread(blk_dev_desc, part.start, part.size, (void *)buf);

	/* everything goes fine :) */
	ret = 0;

 out:
	return ret;
}

/**
 * get_data_size_emmc() - Get the size of a data partition
 * @data_vol: Name of the GPT partition
 *
 * Retrieves the size in bytes of a GPT partition identified by name.
 * Uses the block device interface configured via CONFIG_PRPL_BOOT_MMC_IFNAME
 * and CONFIG_PRPL_BOOT_MMC_DEVICE.
 *
 * The size is calculated as: partition_size = number_of_blocks * block_size
 *
 * Return: Partition size in bytes, or 0 on error (NULL pointer, device not
 *         found, or partition not found)
 */
long long get_data_size_emmc(const char *data_vol)
{
	char *ifname = CONFIG_PRPL_BOOT_MMC_IFNAME;
	int dev = CONFIG_PRPL_BOOT_MMC_DEVICE;
	struct blk_desc *blk_dev_desc;
	struct disk_partition part;
	int err;
	long long partition_size = 0;

	if (!data_vol)
		goto out;

	blk_dev_desc = blk_get_dev(ifname, dev);
	if (!blk_dev_desc) {
		printf("Cannot find block device for %s:%d\n", ifname, dev);
		goto out;
	}
	err = part_get_info_by_name(blk_dev_desc, data_vol, &part);
	if (err < 0) {
		printf("Cannot find partition %s (err = %d)\n", data_vol, err);
		goto out;
	}
	partition_size = part.size * part.blksz;
 out:
	return partition_size;
}
