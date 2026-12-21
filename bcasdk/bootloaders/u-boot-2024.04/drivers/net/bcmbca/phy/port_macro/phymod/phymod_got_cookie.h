// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#ifndef __PHYMOD_GOT_COOKIE_H__
#define __PHYMOD_GOT_COOKIE_H__

/*
 * Single source of truth for the GOT boundary cookies. phymod.lds.S embeds
 * these as QUAD() literals around the .got section; phymod_interface_export.c
 * scans memory for the same bit patterns to locate that section at runtime.
 * Values must stay plain hex (no C integer suffix) so they parse cleanly
 * both as a linker-script expression and as a C constant.
 */
#define PHYMOD_GOT_BEGIN_COOKIE 0x474F54424547494E /* "GOTBEGIN" */
#define PHYMOD_GOT_END_COOKIE   0x474F545F454E445F /* "GOT_END_" */

#endif /* __PHYMOD_GOT_COOKIE_H__ */
