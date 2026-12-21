/*
 * Checksum calculation Module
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
 * $Id: bcm_chsum.c 821234 2023-02-06 14:16:52Z $
 */

#include <bcm_chsum.h>
#include <osl.h>

#define CHSUM_FLET32_INIT_VALUE	0xffffffffu	/* Initial Fletcher32 checksum value */
#define CHSUM_FLET32_ITER	683442530u	/* Safe iteration for Fletcher64 checksum */
#define DWORDS_IN_BYTES(bytes)	(bytes/4u)

/* init fletcher info structure for fletcher64 checksum calculation:
 * info - returned initialized struct
 * data - pointer to data start
 * data_size - size of all the data
 * chunk_size - size of chunks that bcm_chsum_fletcher64 will calculate on each call
 */
int
bcm_chsum_fletcher64_init(fletcher64_info_t *info, uint32 *data,
	uint32 data_size, uint32 chunk_size)
{
	/* Padding is not supported since ro and text sections are alligned */
	if (data_size % 4u) {
		return BCME_UNSUPPORTED;
	}

	if (data_size == 0 || chunk_size == 0 || chunk_size > data_size) {
		return BCME_BADARG;
	}

	info->data = data;
	info->dwords = DWORDS_IN_BYTES(data_size);
	info->chunk_dwords = DWORDS_IN_BYTES(chunk_size);
	info->sum1 = CHSUM_FLET32_INIT_VALUE;
	info->sum2 = CHSUM_FLET32_INIT_VALUE;
	info->check_sum = 0;
	info->tlen = 0;

	return BCME_OK;
}

/* bcm_chsum_fletcher64 works with info structure that should be initialized
 * in bcm_chsum_fletcher64_init.
 * bcm_chsum_fletcher64 calculates a checksum by a given chunk size and returns BCME_NOTREADY
 * when the chunk is calculated. When all the data is calculated and a checksum is ready
 * returned BCME_OK.
 */
int
bcm_chsum_fletcher64(fletcher64_info_t *info)
{
	uint32 cur_chunk = info->chunk_dwords;

	while (info->dwords) {
		/* cur_tlen is a minimum between number of a safe iteration
		 * before sum2 would become too big, data size left, chunk size left,
		 * and tlen from previous run.
		 */
		uint32 cur_tlen = (info->tlen == 0) ? CHSUM_FLET32_ITER : info->tlen;
		cur_tlen = MIN(cur_tlen, info->dwords);
		cur_tlen = MIN(cur_tlen, cur_chunk);

		info->dwords -= cur_tlen;
		cur_chunk -= cur_tlen;

		/* save a number of iterations left to the next run */
		if (info->dwords == 0) {
			info->tlen = 0;
		} else if (info->tlen > info->chunk_dwords) {
			info->tlen = info->tlen - cur_tlen;
		} else if (cur_chunk) {
			info->tlen = 0;
		} else {
			info->tlen = CHSUM_FLET32_ITER - cur_tlen;
		}
		/* checksum loop */
		do {
			info->sum1 += *info->data++;
			info->sum2 += info->sum1;
		} while (--cur_tlen);

		if (info->tlen == 0) {
			/* first reduction step to reduce sums to 32 bits */
			info->sum1 = (info->sum1 & CHSUM_FLET32_INIT_VALUE) + (info->sum1 >> 32u);
			info->sum2 = (info->sum2 & CHSUM_FLET32_INIT_VALUE) + (info->sum2 >> 32u);
		}
		/* chunk is done but checksum calculation is not ready yet */
		if (cur_chunk == 0 && info->dwords != 0) {
			return BCME_NOTREADY;
		}
	}
	/* second reduction step to reduce sums to 32 bits */
	info->sum1 = (info->sum1 & CHSUM_FLET32_INIT_VALUE) + (info->sum1 >> 32u);
	info->sum2 = (info->sum2 & CHSUM_FLET32_INIT_VALUE) + (info->sum2 >> 32u);
	info->check_sum = info->sum2 << 32u | info->sum1;

	/* checksum is ready */
	return BCME_OK;
}
