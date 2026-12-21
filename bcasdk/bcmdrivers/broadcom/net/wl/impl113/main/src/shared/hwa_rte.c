/*
 * Broadcom HWA driver RTE layer
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: hwa_rte.c 852097 2025-02-17 10:58:05Z $
 */

#include <bcmutils.h>
#include <rte_cons.h>
#include <hndsoc.h>
#include <ethernet.h>
#include <bcmevent.h>
#include <hwa_rte.h>
#include <hwa_lib.h>
#include <bcm_scheduler_s3.h>

#define AXI_MEM16_FMT	" AXI_MEM16<0x%08x> value<0x%04x>"
#define AXI_MEM32_FMT	" AXI_MEM32<0x%08x> value<0x%08x>"
static void
BCMPAGEABLEFN(hnd_cons_hwa_dump)(void *arg, int argc, char *argv[])
{
	hwa_mem_addr_t axi_mem_addr;
	uint32 u32, size, count, c_idx;
	uint16 u16;

	// 1. Usage:  dhd -i eth1 cons "hwa dump -b <blocks> -v -r -s -f <HWA fifos> -h"
	// 2. Usage:  dhd -i eth1 cons "hwa mem [addr] [size] [val]"
	// NOTE: use "md" console command to dump sysmem "md [addr] [size] [count]
	// i.e. dhd -i eth1 cons "md 0x4bd7c0 4 32"
	if (argc < 2) {
		HWA_PRINT("Wrong argument!\n");
		return;
	}

	if (strcmp(argv[1], "mem") == 0) {
		// dhd -i eth1 cons "hwa mem [0x28509000] [4] [0x12345678]"

		if (argc < 4) {
			HWA_PRINT("Wrong argument!\n");
			return;
		}

		axi_mem_addr = bcm_strtoul(argv[2], NULL, 0);
		size = bcm_strtoul(argv[3], NULL, 0);
		if (size != 2 && size != 4) {
			HWA_PRINT("Wrong argument!\n");
			return;
		}

		if (argv[4]) {
#if defined(WLTEST)
			/* SET */
			if (size == 2) {
				u16 = (uint16)bcm_strtoul(argv[4], NULL, 0);
				HWA_WR_MEM16("AXI_MEM", uint16, axi_mem_addr, &u16);
				HWA_PRINT("Set" AXI_MEM16_FMT "\n", axi_mem_addr, u16);
			}
			else {
				u32 = (uint32)bcm_strtoul(argv[4], NULL, 0);
				HWA_WR_MEM32("AXI_MEM", uint32, axi_mem_addr, &u32);
				HWA_PRINT("Set" AXI_MEM32_FMT "\n", axi_mem_addr, u32);
			}
#endif
		} else {
			/* GET */
			if (size == 2) {
				HWA_RD_MEM16("AXI_MEM", uint16, axi_mem_addr, &u16);
				HWA_PRINT("Get" AXI_MEM16_FMT "\n", axi_mem_addr, u16);
			} else {
				HWA_RD_MEM32("AXI_MEM", uint32, axi_mem_addr, &u32);
				HWA_PRINT("Get" AXI_MEM32_FMT "\n", axi_mem_addr, u32);
			}
		}
#if defined(BCMDBG) || defined(HWA_DUMP)
	} else if (strcmp(argv[1], "dump") == 0) {
		// dhd -i eth1 cons "hwa dump -b <blocks> -v -r -s -f <HWA fifos> -h"
		char dump_args[65], *args = NULL;
		hwa_dev_t *dev = (hwa_dev_t *)arg;

		if (argc >= 3) {
			int i, len = 0;

			memset(dump_args, 0, sizeof(dump_args));
			for (i = 2; i < argc; i++) {
				if ((len + strlen(argv[i]) + 1) < sizeof(dump_args)) {
					len += snprintf(dump_args + len,
						sizeof(dump_args) - len,
						"%s%c", argv[i], ' ');
				}
			}
			args = dump_args;
		}
		hwa_dhd_dump(dev, args);
#endif
	} else if (strcmp(argv[1], "membytes") == 0) {
		// dhd -i eth1 cons "hwa membytes [0x28509000] [4] [32]"
		if (argc < 5) {
			HWA_PRINT("Wrong argument!\n");
			return;
		}

		axi_mem_addr = bcm_strtoul(argv[2], NULL, 0);
		size = bcm_strtoul(argv[3], NULL, 0);
		if (size != 2 && size != 4) {
			HWA_PRINT("Wrong argument!\n");
			return;
		}
		count = bcm_strtoul(argv[4], NULL, 0);
		/* GET */
		for (c_idx = 0; c_idx < count; c_idx++) {
			if (size == 2) {
				HWA_RD_MEM16("AXI_MEM", uint16, axi_mem_addr, &u16);
				HWA_PRINT("Get" AXI_MEM16_FMT "\n", axi_mem_addr, u16);
				axi_mem_addr += 2;
			} else {
				HWA_RD_MEM32("AXI_MEM", uint32, axi_mem_addr, &u32);
				HWA_PRINT("Get" AXI_MEM32_FMT "\n", axi_mem_addr, u32);
				axi_mem_addr += 4;
			}
		}
	} else {
		HWA_PRINT("Wrong argument!\n");
		return;
	}
}

int
BCMATTACHFN(hwa_probe)(struct hwa_dev *dev, uint irq, uint coreid, uint unit,
	osl_ext_task_t* thread, uint bus)
{
	int ret = BCME_OK;

	HWA_FTRACE(HWA00);

	HWA_ASSERT(dev != (hwa_dev_t*)NULL);

	BCM_REFERENCE(irq);

	if (!dev)
		return BCME_BADARG;

	/* Add "hwa" dump function for debug */
	if (!hnd_cons_add_cmd("hwa", hnd_cons_hwa_dump, dev)) {
		HWA_ERROR(("%s: hnd_cons_add_cmd hwa%d failed\n", HWA00, unit));
	}

	if (hwa_wlc_module_register(dev)) {
		HWA_ERROR(("%s wlc_module_register() failed\n", HWA00));
		ret = BCME_ERROR;
	}

	return ret;
}

void
BCMATTACHFN(hwa_osl_detach)(struct hwa_dev *dev)
{
}
