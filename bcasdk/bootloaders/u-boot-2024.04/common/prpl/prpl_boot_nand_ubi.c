// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2026 Farhan Ali <farhan.ali@broadcom.com>
 */
#include <prpl/prpl_boot_nand_ubi.h>
#include <part.h>
#include <ubi_uboot.h>

/**
 * board_read_firmware_ubi() - Read firmware from a ubi volume
 * @volume: Name of the GPT partition to read from
 * @buf: Buffer to store the read data
 *
 * Reads the entire content of a ubi volume identified by name into
 * the provided buffer. Uses the ubi cli with the mtd device specified
 * by PRPL_BOOT_NAND_UBI_MTD_DEVICE
 *
 * The function performs the following steps:
 * 1. Attaches the UBI device backing CONFIG_PRPL_BOOT_NAND_UBI_MTD_DEVICE
 * 2. Looks up the volume by name
 * 3. Reads the whole volume into the buffer
 *
 * Return: 0 on success, negative error code on failure
 */
int board_read_firmware_ubi(const char *volume, char *buf)
{
	char *mtd_dev = CONFIG_PRPL_BOOT_NAND_UBI_MTD_DEVICE;
	int err, ret = -1;

	/*
	 * attach ubi device
	 */
	err = ubi_part(mtd_dev, NULL);
	if (err) {
		printf("Cannot attach ubi device on mtd %s (err = %d)\n", mtd_dev, err);
		goto out;
	}

	/*
	 * read volume (size 0 reads the whole volume)
	 */
	err = ubi_volume_read((char *)volume, buf, 0);
	if (err) {
		printf("Cannot read ubi volume %s (err = %d)\n", volume, err);
		goto out;
	}

	/* everything goes fine :) */
	ret = 0;

 out:
	return ret;
}

/**
 * get_data_size_ubi() - Get the size of a data partition
 * @data_vol: Name of the ubi volume
 *
 * Retrieves the size in bytes of a ubi volume identified by name.
 * Uses the ubi cli with the mtd device specified
 * by PRPL_BOOT_NAND_UBI_MTD_DEVICE
 *
 * The size is calculated as: partition_size = number_of_reserved_lebs * leb_size
 *
 * Return: Partition size in bytes, or 0 on error (NULL pointer, device not
 *         found, or partition not found)
 */
long long get_data_size_ubi(const char *data_vol)
{
	char *mtd_dev = CONFIG_PRPL_BOOT_NAND_UBI_MTD_DEVICE;
	struct ubi_device *ubi;
	struct ubi_volume *vol;
	long long partition_size = 0;
	int err, i;

	if (!data_vol)
		goto out;

	err = ubi_part(mtd_dev, NULL);
	if (err) {
		printf("Cannot attach ubi device on mtd %s (err = %d)\n", mtd_dev, err);
		goto out;
	}

	ubi = ubi_devices[0];
	for (i = 0; i < ubi->vtbl_slots; i++) {
		vol = ubi->volumes[i];
		if (!vol)
			continue; /* Empty record */

		if (strcmp(vol->name, data_vol) == 0) {
			partition_size = (long long)vol->reserved_pebs * vol->usable_leb_size;
			break;
		}
	}

	if (!partition_size)
		printf("Cannot find ubi volume %s\n", data_vol);

 out:
	return partition_size;
}

