/* SPDX-License-Identifier: GPL-2.0+
 *
 * Copyright (C) 2022 Philippe Reynes <philippe.reynes@softathome.com>
 */
#ifndef __PRPL_BOOT_NAND_UBI_H
#define __PRPL_BOOT_NAND_UBI_H

/**
 * board_read_firmware_ubi() - Read firmware from a ubi volume
 * @volume: Name of the GPT partition to read from
 * @buf: Buffer to store the read data
 *
 * Reads the entire content of a ubi volume identified by name into
 * the provided buffer. Uses the ubi cli with the mtd device specified
 * by  PRPL_BOOT_NAND_UBI_MTD_DEVICE
 *
 * Return: 0 on success, negative error code on failure
 */
int board_read_firmware_ubi(const char *volume, char *buf);

/**
 * get_data_size_ubi() - Get the size of a data partition
 * @data_vol: Name of the GPT partition
 *
 * Retrieves the size in bytes of a ubi volume identified by name.
 * Uses the ubi cli with the mtd device specified
 * by PRPL_BOOT_NAND_UBI_MTD_DEVICE
 *
 * Return: Partition size in bytes, or 0 on error
 */
long long get_data_size_ubi(const char *data_vol);
#endif
