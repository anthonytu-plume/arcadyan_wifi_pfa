/*
 * FIS (Force Immediate Save) Headers and Definition for DHD
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id$
 */

#ifndef _DHD_FIS_DUMP_H_INCLUDED_
#define _DHD_FIS_DUMP_H_INCLUDED_

#define FIS_DONE_DELAY_MIN	3u

enum asm_core_type {
	NA = 0,
	CPUSUB = 1,
	DIG = 2,
	PHY1PHY2 = 3,
	PHYRX1 = 4,
	PHYRX2 = 5,
	PHYRX4 = 6,
	D11MAC1 = 7,
	D11MAC2 = 8,
	CHIP_ALL = 9,
	CHIP_WO_DIG = 10,
	CHIP_MAC_PHY = 11,
	LAST
};

enum fis_cur_status {
	/* no any configuration */
	SR_NOT_INIT_YET = 0,
	/* disabled before asm load */
	SR_DISABLED = 1,
	/* asm_download */
	SR_ASM_LOAD = 2,
	/* asm load and SR enable */
	SR_ENABLED = 3,
	/* FIS triggered */
	SR_FIS_TRIG = 4,
	/* Reset done  */
	SR_FIS_RESET = 5
};

/* Trigger type - can add more types */
enum fis_trig_type {
	PMU_FIS_TRIGGER = 0,
	PCIE_FIS_TRIGGER = 1,
	MAC_FIS_TRIGGER = 2,
	PHY_FIS_TRIGGER = 3,
	MAX_FIS_TRIGGER
};

struct dhd_fis {
	int cur_asm;
	enum fis_cur_status fis_status;
	int delay;
	bool deinit;
	bool fis_trig_iovar;
	bool dump_ready;
	enum fis_trig_type trigger_type;
	enum asm_core_type core_type;
};

typedef struct dhd_pub dhd_pub_t;

void dhd_fis_dump(dhd_pub_t *dhd, bool asm_dump);
void dhd_fis_init(dhd_pub_t *dhd);
void dhd_fis_deinit(dhd_pub_t *dhd);
int dhd_fis_reset(dhd_pub_t *dhd, bool force_reset);
int dhd_fis_trigger(dhd_pub_t *dhd, int trigger_type, bool is_iovar);
int dhd_fis_sr_init(dhd_pub_t *dhd);
int dhd_fis_asm_load(dhd_pub_t *dhd, int core, bool is_iovar);
int dhd_fis_enable_sreng(dhd_pub_t *dhd);
void dhd_fis_reset_status(dhd_pub_t *dhd);
struct bcm_dump_context;
int dhd_fis_get_dump(dhd_pub_t *dhd, bool asm_dump, struct bcm_dump_context *dump);
#endif /* _DHD_FIS_DUMP_H_INCLUDED_ */
