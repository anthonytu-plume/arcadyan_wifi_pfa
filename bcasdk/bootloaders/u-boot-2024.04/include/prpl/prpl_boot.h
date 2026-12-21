/* SPDX-License-Identifier: GPL-2.0+
 *
 * Copyright (C) 2026 Mohamed-Nour TOUMI <mohamed.toumi_ext@softathome.com>
 *
 */
#ifndef __PRPL_BOOT_H__
#define __PRPL_BOOT_H__

#include <asm/u-boot.h>

/**
 * do_bootprpl() - U-Boot command entrypoint for prpl boot
 * @argc: Argument count
 * @argv: Argument vector
 *
 * This function serves as the exported command entry point.
 * It optionally accepts a configuration.
 *
 * If no configuration is provided, the default one is used.
 *
 * Supports to load a FIT from:
 *   - a raw partition
 *   - a file inside an ext4 partition
 *
 * Returns:
 * 0 on success or a negative value otherwise.
 */
int do_bootprpl(int argc, char *const argv[]);
int board_read_firmware(const char *volume, char *buf);
long long get_data_size(const char *data_vol);

int prpl_ft_system_setup(void *blob, struct bd_info *bd);
int load_fit_raw(const char *volume, ulong loadaddr);

#endif /* __PRPL_BOOT_H__ */
