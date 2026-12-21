/* SPDX-License-Identifier: GPL-2.0+
 *
 * Copyright (C) 2022 Philippe Reynes <philippe.reynes@softathome.com>
 */
#ifndef __PRPL_BOOT_MMC_H
#define __PRPL_BOOT_MMC_H

/**
 * board_read_firmware_emmc() - Read firmware from a GPT partition
 * @volume: Name of the GPT partition to read from
 * @buf: Buffer to store the read data
 *
 * Reads the entire content of a GPT partition identified by name into
 * the provided buffer. Uses the block device interface configured via
 * CONFIG_PRPL_BOOT_MMC_IFNAME and CONFIG_PRPL_BOOT_MMC_DEVICE.
 *
 * Return: 0 on success, negative error code on failure
 */
int board_read_firmware_emmc(const char *volume, char *buf);

/**
 * get_data_size_emmc() - Get the size of a data partition
 * @data_vol: Name of the GPT partition
 *
 * Retrieves the size in bytes of a GPT partition identified by name.
 * Uses the block device interface configured via CONFIG_PRPL_BOOT_MMC_IFNAME
 * and CONFIG_PRPL_BOOT_MMC_DEVICE.
 *
 * Return: Partition size in bytes, or 0 on error
 */
long long get_data_size_emmc(const char *data_vol);
#endif
