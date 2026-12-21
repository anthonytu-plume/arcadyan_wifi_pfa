/*
 * Memory (1-Bit Flip) Health Check Module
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
 * $Id: rte_memhc.c 843750 2024-08-21 12:26:01Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmendian.h>
#include <rte.h>
#include <rte_mem.h>
#include <rte_memhc.h>
#include <wlc_types.h>
#include <dngl_api.h>
#include <dngl_stats.h>
#include <bcm_context.h>

typedef struct rte_mem_hc_info {
	uint64			check_sum_ref;		/* reference check sum */
	bool			check_sum_run;		/* check sum during calculation */
	bool			check_sum_error;	/* check sum error */
	bool			enabled;		/* System is idle, so it can scan memory */
	uint8			PAD;			/* 8 bit padding */
	uint32			check_sum_err_time;	/* check sum first error time */
	osl_t			*osh;			/* osh for malloc */
	fletcher64_info_t	*flet;			/* fletcher info */
	uint64			last_pkt_count;		/* pktcount used for busy check */
	void			*dngl;			/* dngl for system busy check */
	uint32			idle_cnt;	/* Increased when pktcnt is lower than threshold */
} rte_mem_hc_info_t;

/* The amount of memory in bytes to be read for chksum calculation in watchdog */
#define RTE_MEM_CHUNK_SIZE		(8 * 1024u)

/* If the watchdog interval is 2000msec, pkt threshold is 16000.
 * This rougly means pkt per sec is more than 8000, memory hc is disabled
 * It's 96mbps if all the packet len is 1500bytes
 */
#define RTE_MEM_CHECK_PKTCNT_THRHLD	(WATCHDOG_INTERVAL_MS * 8u)

/* tx/rx count should be lower than the threshold
 * for RTE_MEM_CHECK_IDLE_CNT in a row(idle count) to run mem chksum
 */
#define RTE_MEM_CHECK_IDLE_CNT		3

#define MEM_HC_ERROR(args) printf args

/* memory checker global info */
static rte_mem_hc_info_t *rte_mem_hc_info = NULL;

static void rte_mem_get_data_info(uint32 *data_size, uint32 **data);
static bool rte_mem_check_allowed(void);
static uint32 rte_mem_check_on_trap(void *arg, uint8 trap_type);

void
BCMATTACHFN(rte_mem_healthcheck_init)(osl_t *osh)
{
	rte_mem_hc_info = MALLOCZ(osh, sizeof(rte_mem_hc_info_t));
	if (rte_mem_hc_info == NULL) {
		MEM_HC_ERROR(("Memory Health check init module malloc failed\n"));
		HND_DIE();
		return;
	}

	rte_mem_hc_info->flet = MALLOCZ(osh, sizeof(fletcher64_info_t));
	if (rte_mem_hc_info->flet == NULL) {
		MEM_HC_ERROR(("Memory Health check init flet info malloc failed\n"));
		MFREE(osh, rte_mem_hc_info, sizeof(rte_mem_hc_info_t));
		HND_DIE();
		return;
	}

	rte_mem_hc_info->osh = osh;

	/* init vars */
	rte_mem_hc_info->check_sum_ref = 0;
	rte_mem_hc_info->check_sum_run = FALSE;
	rte_mem_hc_info->check_sum_error = FALSE;
	rte_mem_hc_info->check_sum_err_time = 0;

	if (hnd_register_trapnotify_callback(rte_mem_check_on_trap, NULL) < 0) {
		MEM_HC_ERROR(("mem hc init: Register trap callback failed\n"));
		return;
	}
}

/* returns start and size of ram_mpu_region */
static void
rte_mem_get_data_info(uint32 *data_size, uint32 **data)
{
	hnd_image_info_t mem_info;

	hnd_image_info(&mem_info);

#ifdef BCM_EXCVTBL_RELOC
	/* First page is set to no access, skip this page */
	mem_info._ram_mpu_region_start += PAGE_SIZE;
#endif /* BCM_EXCVTBL_RELOC */

	*data_size = (uint32)(mem_info._rodata_end - mem_info._ram_mpu_region_start);
	*data = (uint32 *)mem_info._ram_mpu_region_start;
}

/* Memory checker health check function, calculates a chcecksum on read_only
 * and text sections in order to find 1-bit flip error
 */
void
rte_mem_healthcheck(void)
{
	uint32 data_size, *data;

	if (rte_mem_hc_info == NULL) {
		MEM_HC_ERROR(("Memory hc info not inited!\n"));
		HND_DIE();
		return;
	}

	if (!rte_mem_check_allowed()) {
		return;
	}

	rte_mem_get_data_info(&data_size, &data);

	/* calculate reference checksum on first health check */
	if (rte_mem_hc_info->check_sum_ref == 0) {
		if (bcm_chsum_fletcher64_init(rte_mem_hc_info->flet,
			data, data_size, data_size) < 0) {
			MEM_HC_ERROR(("Reference fletcher64_init failed!\n"));
			HND_DIE();
			return;
		}

		if (bcm_chsum_fletcher64(rte_mem_hc_info->flet) == BCME_OK) {
			rte_mem_hc_info->check_sum_ref = rte_mem_hc_info->flet->check_sum;
		} else {
			MEM_HC_ERROR(("Failed to calculate reference checksum!\n"));
			HND_DIE();
		}
	} else {
		/* init params for a new checksum */
		if (!rte_mem_hc_info->check_sum_run) {
			if (bcm_chsum_fletcher64_init(rte_mem_hc_info->flet,
				data, data_size, RTE_MEM_CHUNK_SIZE) < 0) {
				MEM_HC_ERROR(("Memory check: fletcher64_init failed!\n"));
				return;
			}
			rte_mem_hc_info->check_sum_run = TRUE;
		}

		/* compare a new checksum with a reference checksum when it ready */
		if (bcm_chsum_fletcher64(rte_mem_hc_info->flet) == BCME_OK) {
			rte_mem_hc_info->check_sum_run = FALSE;

			/* 1-Bit Flip error found */
			if (rte_mem_hc_info->flet->check_sum != rte_mem_hc_info->check_sum_ref) {
				MEM_HC_ERROR((CI_ERROR_PREFIX "Memory check: BITFLIP Error/"
					"RO data corrupted!\n" CI_ERROR_POSTFIX));
				rte_mem_hc_info->check_sum_error = TRUE;
				/* store 1-Bit Flip first error time */
				if (rte_mem_hc_info->check_sum_err_time == 0) {
					rte_mem_hc_info->check_sum_err_time = OSL_SYSUPTIME();
				}
#ifndef BCM_MEM_HEALTH_CHK_NO_TRAP
				HND_DIE();
#endif /* BCM_MEM_HEALTH_CHK_NO_TRAP */
			}
		}
	}
}

/* Check 1-Bit Flip on trap before rodata and fastpath used for trap handler. */
static uint32
rte_mem_check_on_trap(void *arg, uint8 trap_type)
{
	uint32 data_size, *data;

	BCM_REFERENCE(arg);
	BCM_REFERENCE(trap_type);

	/* no need to run if error is found */
	if (rte_mem_hc_info == NULL || rte_mem_hc_info->check_sum_error ||
		rte_mem_hc_info->check_sum_ref == 0) {
		return 0;
	}

	rte_mem_get_data_info(&data_size, &data);

	/* calculate checksum on trap */
	if (bcm_chsum_fletcher64_init(rte_mem_hc_info->flet,
		data, data_size, data_size) < 0) {
		MEM_HC_ERROR(("Memory check on trap: fletcher64_init failed!\n"));
		return 0;
	}

	if (bcm_chsum_fletcher64(rte_mem_hc_info->flet) == BCME_OK) {
		/* 1-Bit Flip error found */
		if (rte_mem_hc_info->flet->check_sum != rte_mem_hc_info->check_sum_ref) {
			rte_mem_hc_info->check_sum_error = TRUE;
			if (rte_mem_hc_info->check_sum_err_time == 0) {
				rte_mem_hc_info->check_sum_err_time = OSL_SYSUPTIME();
			}
			MEM_HC_ERROR((CI_ERROR_PREFIX "Memory check: BITFLIP Error/"
				"RO data corrupted!\n" CI_ERROR_POSTFIX));
		}
	}

	return 0;
}

static bool
rte_mem_check_allowed(void)
{
	dngl_stats_t stats;
	uint64 total_pkt_count;
	uint32 pkt_count;

	if (rte_mem_hc_info->dngl == NULL) {
		return FALSE;
	}

	/* If the reference chksum does not exist, always allows */
	if (rte_mem_hc_info->check_sum_ref == 0) {
		return TRUE;
	}

	dngl_get_netif_stats(rte_mem_hc_info->dngl, &stats);

	total_pkt_count = stats.rx_packets;
	total_pkt_count += stats.tx_packets;

	/* Get the pkt cnt diff from the last watchdog */
	pkt_count = total_pkt_count - rte_mem_hc_info->last_pkt_count;

	/* Save pkt cnt for the next run */
	rte_mem_hc_info->last_pkt_count = total_pkt_count;

	/* If pkt count is less than the threshold for the idle count, memhc is enabled
	 * If pkt count is more than the threshold, memhc is disabled right away
	 */
	if (pkt_count < RTE_MEM_CHECK_PKTCNT_THRHLD) {
		rte_mem_hc_info->idle_cnt++;
		if (rte_mem_hc_info->idle_cnt > RTE_MEM_CHECK_IDLE_CNT) {
			rte_mem_hc_info->enabled = TRUE;
		}
	} else {
		rte_mem_hc_info->idle_cnt = 0;
		rte_mem_hc_info->enabled = FALSE;
	}

	return rte_mem_hc_info->enabled;
}

void
rte_mem_check_set_dngl_ctxt(void *ctx)
{
	/* no need to run if error is found */
	if (rte_mem_hc_info == NULL) {
		return;
	}

	rte_mem_hc_info->dngl = ctx;
}
