// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (C) 2026 Mohamed-Nour TOUMI <mohamed.toumi_ext@softathome.com>
 *
 */
#include <command.h>

#include <prpl/prpl_boot.h>

/**
 * do_bootprpl_cmd() - U-Boot command wrapper for prpl boot
 * @cmdtp: Command table entry (unused)
 * @flag: Command flags (unused)
 * @argc: Number of arguments
 * @argv: Array of argument strings
 *
 * Implements the 'bootprpl' U-Boot command. This is a thin wrapper around
 * do_bootprpl() that validates argument count before invoking the core
 * boot logic.
 *
 * Usage: bootprpl [conf_uname]
 *   - conf_uname: Optional FIT configuration name
 *
 * Return: CMD_RET_USAGE if too many arguments, otherwise returns the result
 *         from do_bootprpl()
 */
static int do_bootprpl_cmd(struct cmd_tbl *cmdtp, int flag, int argc, char *const argv[])
{
	(void)cmdtp;
	(void)flag;

	if (argc > 2)
		return CMD_RET_USAGE;

	return do_bootprpl(argc, argv);
}

U_BOOT_CMD(bootprpl, 2, 0, do_bootprpl_cmd,
	   "prpl boot command (retrieve the bank from U-Boot DTB to load the FIT)",
	   "[conf_uname] - configuration specification\n"
);
