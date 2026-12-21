/* SPDX-License-Identifier: GPL-2.0+
 *
 *  Copyright 2021 Broadcom Ltd.
 */

#ifndef _68850_MISC_H
#define _68850_MISC_H

/* PERF */
struct PerfControl {
	u32        RevID;             /* (00) word 0 */
#define CHIP_ID_SHIFT   8
#define CHIP_ID_MASK    (0xfffff << CHIP_ID_SHIFT)
#define REV_ID_MASK     0xff
};

#define PERF_BASE              0x84210000
#define PERF ((struct PerfControl * const)PERF_BASE)

#endif
