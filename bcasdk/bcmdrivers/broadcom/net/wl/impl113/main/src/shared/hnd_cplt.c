/*
 * This is specific to pcie full dongle for now.
 * handles data structures and functions for rx completion operation
 * Shared utils between bus layer and WL layer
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
 * $Id: hnd_cplt.c 880313 2026-10-09 10:28:24Z $
 *
 */
#include <bcm_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <hnd_cplt.h>
#ifdef HNDRCH
#include <hndbme.h>
#include <sbtopcie.h>
#if !defined(HNDRCH_SW)
#include <hwa_lib.h>
#endif /* ! HNDRCH_SW */
#endif /* HNDRCH */

// #define RXCPL_DEBUG_BUILD

#if defined(RXCPL_DEBUG_BUILD)
#define RXCPL_DEBUG(args)	printf args
#else
#define RXCPL_DEBUG(args)
#endif
#define	RXCPL_ERROR(args)	printf args

/** Section:  RxCpl info pool */
#define RXCPL_INFO_POOLS_NUM		3	/* Pool for every rxcpl_info_t::type */

#define RXCPL_INFO_POOL_ELEM(type, pool, tbl_idx)	\
	((type *)((pool)->tbl_addr + ((pool)->item_sz * (tbl_idx))))

typedef struct rxcpl_info_pool {
	rxcpl_info_t	* free_list;	/* RxCpl's free list */
	uint8		* tbl_addr;	/* pool memory */
	uint16		avail;		/* Available RxCpl's */
	uint16		item_sz;	/* Size of RxCpl info element */
	uint16		depth;		/* depth of the pool */
	rxcpl_drain_cb_t drain_cb;
	void		*drain_ctx;
} rxcpl_info_pool_t;

/* If RCH is supported then RxCpl info's are used only non-ampdu traffic (NAR).
 * So allocating only 128 Elements
 */
#define RXCPL_INFO_SDU_NAR_DEPTH	128

/* Rx Completion info system context */
typedef struct rxcpl_info_sys {
	rxcpl_info_pool_t * pool[RXCPL_INFO_POOLS_NUM];
	void		* osh;
#if defined(HNDRCH)
#if defined(HNDRCH_SW)
	struct {
		uint32	key_d2h;	/* BME key for D2H DMA xfer */
		int	eng_idx[BME_ENG_MAX];	/* Array of active bme_copy eng_idx */
		void	* rxcple_rch[BME_ENG_MAX]; /* preallocated bcmpcie_rxcple_rch_t buffers */
		uint8	copy_iter;	/* index (write) to next free slot in eng_idx array */
		uint8	sync_iter;	/* index (read) of first in-prog slot in eng_idx array */
		uint8	active_cnt;	/* Count of RCH pageout in progress */
		uint8	engines;	/* No of SW BME engines supported (CAP) */
	} bme;
#endif /* HNDRCH_SW */
	uint16		max_rch_sdu_cnt;		/* Max SDU's in an RCH */
	uint16		bcmpcie_rxcple_rch_size;	/* Max size of RCH in headroom */
	uint16		rxcpl_data_offset;		/* Rx data offset */
#endif /* HNDRCH */
	bool		rch_to_host;	/* Host capability of RCH */
	bool		tid_to_host;	/* Host capability of tid in RxCPl */

	/* RxCpl Statistics */
	uint32		alloc_cnt;
	uint32		free_cnt;
	uint32		failures;

	/* D2H RxCpl drain Statistics */
	struct {
		uint32		poll_count;
		uint32		sum;
		uint32		avg_time;
		uint32		max_time;
		uint32		last_time;
	} drain;

} rxcpl_info_sys_t;

rxcpl_info_sys_t * rxcpl_info_sys_gp = NULL;  // Global Access
static const char * __rxcpl_info_type_name[RXCPL_INFO_POOLS_NUM] = { "sdu", "pdu", "rch" };

#if defined(HNDRCH)
static int	bcm_rxcpl_info_rch_init(rxcpl_info_sys_t * sys, uint16 max_rch_sdu_cnt,
	uint16 rxcpl_data_offset);
#endif /* HNDRCH */

/** Given a rxcpl_id, audits rxcpl_id and returns rxcpl_info */
rxcpl_info_t *
bcm_rxcpl_id_2_info(uint16 rxcpl_id)
{
	rxcpl_info_pool_t * pool;
	uint16  type, tbl_idx;

	type	= RXCPL_ID_GET_TYPE(rxcpl_id);
	ASSERT(type < RXCPL_INFO_POOLS_NUM);
	pool	= rxcpl_info_sys_gp->pool[type];
	tbl_idx = RXCPL_ID_GET_TBL_IDX(rxcpl_id);
	ASSERT(tbl_idx < pool->depth);

	return RXCPL_INFO_POOL_ELEM(rxcpl_info_t, pool, tbl_idx);

} /* bcm_rxcpl_id_2_info() */

/** Allocate rxcpl_info pools based on Host RxCpl capabilities and prepare the free_list */
int
bcm_rxcpl_info_init(osl_t * osh, uint32 rxcpl_max, uint32 hcap2, uint16 max_rch_sdu_cnt,
	uint16 rxcpl_data_offset)
{
	rxcpl_info_sys_t * sys;
	rxcpl_info_t	* rxcpl_info = NULL;
	uint32		mem_sz;
	uint32		sdu_pool_depth;
	uint16		type, tbl_idx;

	if (rxcpl_info_sys_gp != NULL) {
		RXCPL_ERROR(("%s: ERROR: rxcpl_info is already initialized\n", __FUNCTION__));
		return BCME_OK;
	}

	if (rxcpl_max >= RXCPL_INFO_RXCPL_IDS_MAX) {
		RXCPL_ERROR(("%s: Requested rxcpl_max[%d] more than the limit\n",
			__FUNCTION__, rxcpl_max));
		goto rxcpl_info_init_fail;
	}

	mem_sz	= sizeof(rxcpl_info_sys_t);
	sys	= (rxcpl_info_sys_t *)MALLOCZ(osh, mem_sz);
	if (sys == NULL) {
		RXCPL_ERROR(("%s: ERROR: bcm_rxcpl_info allocation fail; size %d, items %d\n",
			__FUNCTION__, mem_sz, rxcpl_max));
		goto rxcpl_info_init_fail;
	}

	rxcpl_info_sys_gp = sys; // Setup global object
	sys->osh = osh;		// Inherits PCIE osh

	if (hcap2 & PCIE_IPC_HCAP2_RX_CMPL_V2) {
		sys->tid_to_host = TRUE;
	}

#if defined(HNDRCH)
	if (hcap2 & PCIE_IPC_HCAP2_RX_CMPL_RCH) {
		sys->rch_to_host = TRUE;
		sdu_pool_depth = RXCPL_INFO_SDU_NAR_DEPTH;

		if (bcm_rxcpl_info_rch_init(sys, max_rch_sdu_cnt,
			rxcpl_data_offset) != BCME_OK) {
			goto rxcpl_info_init_fail;
		}
	} else
#endif /* HNDRCH */
	{
		sys->rch_to_host = FALSE;
		sdu_pool_depth = rxcpl_max;
	}

	RXCPL_ERROR(("%s: HCAP2	tid_to_host[%s] rch_to_host [%s]\n", __FUNCTION__,
		sys->tid_to_host ? "TRUE" : "FALSE", sys->rch_to_host ? "TRUE" : "FALSE"));

	/* Setup RxCpl info pools */
	for (type = 0; type < RXCPL_INFO_POOLS_NUM; type++) {
		rxcpl_info_pool_t * pool;
		rxcpl_info_t * rxcpl_info_next;
		uint16	depth, item_sz;

		tbl_idx = 0;

		switch (type) {
			case RXCPL_INFO_TYPE_SDU:
				item_sz = RXCPL_INFO_SDU_SIZE;
				depth = sdu_pool_depth + 1;
				/* Ignore the RxCpl info with rxcpl_id == 0 */
				tbl_idx = 1;
				break;

			case RXCPL_INFO_TYPE_PDU:
				item_sz = RXCPL_INFO_PDU_SIZE;
				depth = 0;
				break;
#if defined(HNDRCH)
			case RXCPL_INFO_TYPE_RCH:
				if (sys->rch_to_host) {
					item_sz = RXCPL_INFO_RCH_SIZE;
					depth = 1;
				} else {
					item_sz = 0;
					depth = 0;
				}
				break;
#endif /* HNDRCH */

			default:
				depth = 0;
				break;
		}

		if (depth == 0) {
			RXCPL_DEBUG(("%s: rxcpl_info pool[%s] is not enabled\n",
				__FUNCTION__, __rxcpl_info_type_name[type]));
			sys->pool[type] = NULL;
			continue;
		}

		/* Allocate memory for the pool */
		mem_sz	= sizeof(rxcpl_info_pool_t) + (item_sz * depth);
		pool	= (rxcpl_info_pool_t *)MALLOC(osh, mem_sz);
		if (pool == NULL) {
			RXCPL_ERROR(("%s: ERROR: rxcpl_info pool[%s] allocation fail; mem_sz %d\n",
				__FUNCTION__, __rxcpl_info_type_name[type], mem_sz));
			goto rxcpl_info_init_fail;
		}

		/* Setup the pool */
		bzero(pool, mem_sz);
		sys->pool[type]	= pool;
		pool->tbl_addr	= (uint8 *)(pool + 1);
		pool->avail	= 0;
		pool->item_sz	= item_sz;
		pool->depth	= depth;
		pool->free_list = RXCPL_INFO_POOL_ELEM(rxcpl_info_t, pool, tbl_idx);

		/* Add rxcpl_info elements to free_list */
		for (; tbl_idx < pool->depth; tbl_idx++) {
			rxcpl_info = RXCPL_INFO_POOL_ELEM(rxcpl_info_t, pool, tbl_idx);
			rxcpl_info_next = RXCPL_INFO_POOL_ELEM(rxcpl_info_t, pool, (tbl_idx + 1));

			rxcpl_info->next = rxcpl_info_next;
			/* rxcpl_id will be retained for the lifetime */
			rxcpl_info->rxcpl_id.u16 = RXCPL_ID(type, tbl_idx);
			pool->avail++;
		}

		/* Terminate the last rxcpl_info */
		rxcpl_info->next = NULL;

		RXCPL_ERROR(("%s: Allocated RxCpl info pool[%s] depth %d item_sz %d tbl_addr %p\n",
			__FUNCTION__, __rxcpl_info_type_name[type], pool->depth, pool->item_sz,
			pool->tbl_addr));
	}

	return BCME_OK;

rxcpl_info_init_fail:

	return BCME_ERROR;
} /* bcm_rxcpl_info_init() */

/* Destruct RxCpl info pools */
void
BCMATTACHFN(bcm_rxcpl_info_deinit)(osl_t * osh)
{
	rxcpl_info_sys_t * sys;
	uint32		mem_sz;
	uint16          type;

	if (rxcpl_info_sys_gp == NULL) {
		RXCPL_DEBUG(("%s: rxcpl_info is not initialized\n", __FUNCTION__));
		return;
	}

	sys = rxcpl_info_sys_gp;

	/* Destruct RxCpl info pools */
	for (type = 0; type < RXCPL_INFO_POOLS_NUM; type++) {
		rxcpl_info_pool_t * pool = sys->pool[type];

		if (pool == NULL) {
			/* pool is not enabled */
			continue;
		}

#if defined(HNDRCH_SW)
		if ((type == RXCPL_INFO_TYPE_RCH) && sys->rch_to_host) {
			int iter;
			for (iter = 0; iter < BME_ENG_MAX; iter++) {
				MFREE(osh, sys->bme.rxcple_rch[iter], sys->bcmpcie_rxcple_rch_size);
			}
		}
#endif /* HNDRCH_SW */

		mem_sz	= sizeof(rxcpl_info_pool_t) + (pool->item_sz * pool->depth);
		MFREE(osh, pool->tbl_addr, mem_sz);
	}

	mem_sz	= sizeof(rxcpl_info_sys_t);
	MFREE(osh, sys, mem_sz);
	rxcpl_info_sys_gp = NULL;
} /* bcm_rxcpl_info_deinit() */

/** Allocate an rxcpl_info from the requested pool */
rxcpl_info_t *
bcm_rxcpl_info_alloc(uint16 type)
{
	rxcpl_info_sys_t	* sys = rxcpl_info_sys_gp;
	rxcpl_info_pool_t	* pool;
	rxcpl_info_t		* rxcpl_info;

	ASSERT(type < RXCPL_INFO_POOLS_NUM);
	pool = sys->pool[type];
	ASSERT(pool != NULL);

	ASSERT(type != RXCPL_INFO_TYPE_PDU);

	/* Pool exhaustion is a transient RX backpressure condition; return NULL so caller drops */
	if (pool->avail == 0) {
		sys->failures++;
		RXCPL_ERROR(("%s: rxcpl_info in pool %d is not available; failures[%d]\n",
			__FUNCTION__, type, sys->failures));
		if (pool->drain_cb) {
			pool->drain_cb(pool->drain_ctx);
			if (pool->avail != 0)
				goto drained;
		}
		return NULL;
	}

drained:
	rxcpl_info = pool->free_list;
	pool->free_list = rxcpl_info->next;
	rxcpl_info->next = NULL;
	/* Reset RxCpl info control field */
	rxcpl_info->control.u16 = 0;
	RXCPL_INFO_FLAGS_SET_IN_TRANSIT(rxcpl_info);

	pool->avail--;
	sys->alloc_cnt++;

#if defined(BCMDBG)
	if ((pool->free_list == NULL) && (pool->avail != 0)) {
		RXCPL_ERROR(("%s: ERROR: Something is really wrong here, avail %d\n",
			__FUNCTION__, pool->avail));
		ASSERT(!((pool->free_list == NULL) && (pool->avail != 0)));
	}
#endif /* BCMDBG */

	RXCPL_DEBUG(("%s: pool[%s] rxcpl_info[%p] rxcpl_id[%x] avail[%d]\n", __FUNCTION__,
		__rxcpl_info_type_name[type], rxcpl_info, RXCPL_INFO_RXCPL_ID(rxcpl_info),
		pool->avail));

	return rxcpl_info;
} /* bcm_rxcpl_info_alloc() */

/** Release rxcpl_info to the pool */
void
bcm_rxcpl_info_free(rxcpl_info_t * rxcpl_info)
{
	rxcpl_info_pool_t * pool;
	uint16  type;

	/* Should not allocate rxcpl_id == 0 */
	ASSERT(RXCPL_INFO_RXCPL_ID(rxcpl_info) != 0);
	/* Doesn't support chained rxcpl_info */
	ASSERT(rxcpl_info->next == NULL);

	type	= RXCPL_ID_GET_TYPE(RXCPL_INFO_RXCPL_ID(rxcpl_info));
	ASSERT(type < RXCPL_INFO_POOLS_NUM);
	pool	= rxcpl_info_sys_gp->pool[type];
	ASSERT(pool != NULL);

	rxcpl_info->next = pool->free_list;
	pool->free_list = rxcpl_info;

	pool->avail++;
	rxcpl_info_sys_gp->free_cnt++;

	RXCPL_DEBUG(("%s: rxcpl_info[%p] rxcpl_id[%x] avail[%d]\n",
		__FUNCTION__, rxcpl_info, RXCPL_INFO_RXCPL_ID(rxcpl_info), pool->avail));
} /* bcm_rxcpl_info_free() */

uint16
bcm_rxcpl_info_sdu_avail(void)
{
	rxcpl_info_pool_t * pool;

	pool	= rxcpl_info_sys_gp->pool[RXCPL_INFO_TYPE_SDU];
	ASSERT(pool != NULL);

	return pool->avail;
} /* bcm_rxcpl_info_sdu_avail() */

/** Fill RxCpl info for SDU */
void
bcm_rxcpl_info_sdu_data_fill(rxcpl_info_t * rxcpl_info, uint8 ifid, bool dot11,
	uint8 prio, uint8 data_offset, uint16 pktlen, uint32 host_pktid)
{
	rxcpl_info_sys_t * sys = rxcpl_info_sys_gp;
	rxcpl_info_sdu_t * rxcpl_info_sdu;
	uint8 wi_flags;

	rxcpl_info_sdu = (rxcpl_info_sdu_t *)rxcpl_info;
	wi_flags = dot11 ? HWA_RXCPLE_FLAGS_FRAME_802_11 : HWA_RXCPLE_FLAGS_FRAME_802_3;

	rxcpl_info_sdu->control.u8[0] = (uint8)
		(BCM_SBF(ifid, RXCPL_INFO_IFID) |		// 5b
		 BCM_SBF(wi_flags, RXCPL_INFO_WI_FLAGS));	// 3b

	rxcpl_info_sdu->data_offset = data_offset;

	if (sys->tid_to_host) {
		if (pktlen < MAX_REG_PKT_SIZE) {
			rxcpl_info_sdu->data_len.u16 = (uint16)
				(BCM_SBF(pktlen, RXCPL_DATA_LEN_REG_LEN) |	// 12b
				 BCM_SBF(prio, RXCPL_DATA_LEN_REG_PRIO));	// 3b
		} else {
			rxcpl_info_sdu->data_len.u16 = (uint16)
				(BCM_SBF(pktlen, RXCPL_DATA_LEN_JUMBO_LEN) |	// 14b
				 RXCPL_DATA_LEN_IS_JUMBO_MASK);			// Jumbo Frame flag
		}
	} else {
		rxcpl_info_sdu->data_len.u16 = (uint16)BCM_SBF(pktlen, RXCPL_DATA_LEN);
	}

	rxcpl_info_sdu->host_pktid = host_pktid;

} /* bcm_rxcpl_info_sdu_data_fill() */

#if defined(HNDRCH)
static int
bcm_rxcpl_info_rch_init(rxcpl_info_sys_t * sys, uint16 max_rch_sdu_cnt, uint16 rxcpl_data_offset)
{

	sys->max_rch_sdu_cnt = max_rch_sdu_cnt;
	sys->bcmpcie_rxcple_rch_size =	BCMPCIE_RXCPLE_RCH_SIZE(max_rch_sdu_cnt);
	sys->rxcpl_data_offset = rxcpl_data_offset;

	RXCPL_ERROR(("%s: max_rch_sdu_cnt %d bcmpcie_rxcple_rch_size %d bytes "
		"rxcpl_data_offset %d\n", __FUNCTION__, sys->max_rch_sdu_cnt,
		sys->bcmpcie_rxcple_rch_size, sys->rxcpl_data_offset));

	ASSERT(sys->bcmpcie_rxcple_rch_size <= BCMPCIE_RXCPLE_RCH_SIZE_MAX);

#if defined(HNDRCH_SW)
	{
		int iter;

		/* BME_ENG_MAX should be power of 2 */
		STATIC_ASSERT((BME_ENG_MAX & (BME_ENG_MAX - 1)) == 0);
		sys->bme.key_d2h = bme_get_key(sys->osh, BME_USR_D2H);
		ASSERT(sys->bme.key_d2h != BME_INVALID);
		sys->bme.engines = bme_get_user_engines(sys->osh, BME_USR_D2H);
		ASSERT(sys->bme.engines <= BME_ENG_MAX);
		sys->bme.copy_iter = 0;
		sys->bme.sync_iter = 0;
		sys->bme.active_cnt = 0;

		for (iter = 0; iter < BME_ENG_MAX; iter++) {
			sys->bme.eng_idx[iter] = BME_INVALID;
			sys->bme.rxcple_rch[iter] = MALLOC(sys->osh, sys->bcmpcie_rxcple_rch_size);
			if (sys->bme.rxcple_rch[iter] == NULL) {
				RXCPL_ERROR(("%s: rxcple_rch allociation failed\n", __FUNCTION__));
				return BCME_NOMEM;
			}
		}
	}
#else /* ! HNDRCH_SW */
	/* From HWA rev135, RCH preparation and DMA to Host buffer headroom is offloaded to HWA
	 * and HW RCH is initialized in hwa_cpleng_init()
	 */
#endif /* ! HNDRCH_SW */

	return BCME_OK;
} /* bcm_rxcpl_info_rch_init() */

void /* Returns RCH capabilities - sud_cnt, rch_size and host cap */
bcm_rxcpl_info_get_rch_info(bool * rch_to_host, uint16 * max_rch_sdu_cnt,
	uint16 * bcmpcie_rxcple_rch_size, uint16 * rxcpl_data_offset)
{
	if (rch_to_host)
		*rch_to_host = rxcpl_info_sys_gp->rch_to_host;
	if (max_rch_sdu_cnt)
		*max_rch_sdu_cnt = rxcpl_info_sys_gp->max_rch_sdu_cnt;
	if (bcmpcie_rxcple_rch_size)
		*bcmpcie_rxcple_rch_size = rxcpl_info_sys_gp->bcmpcie_rxcple_rch_size;
	if (rxcpl_data_offset)
		*rxcpl_data_offset = rxcpl_info_sys_gp->rxcpl_data_offset;
}

uint16
bcmpcie_rxcple_get_rch_size(void)
{
	return rxcpl_info_sys_gp->bcmpcie_rxcple_rch_size;
}

/** Fill RxCpl info for RCH */
void
bcm_rxcpl_info_rch_fill(rxcpl_info_t * rxcpl_info, uint8 ifid, uint16 prio,
	uint16 rch_cnt, uint32 *rch_host_pktid)
{
	rxcpl_info_sys_t * sys = rxcpl_info_sys_gp;
	rxcpl_info_rch_t * rch;
	uint8 wi_flags;

	rch = (rxcpl_info_rch_t *)rxcpl_info;
	wi_flags = HWA_RXCPLE_FLAGS_RCH | HWA_RXCPLE_FLAGS_FRAME_802_3;

	rch->control.u8[0] = (uint8)
		(BCM_SBF(ifid, RXCPL_INFO_IFID) |		// 5b
		 BCM_SBF(wi_flags, RXCPL_INFO_WI_FLAGS));	// 3b

	RXCPL_INFO_RCH_SET_RCH_CNT(rch, rch_cnt);
	RXCPL_INFO_RCH_SET_HOST_PKTID(rch, rch_host_pktid);

	if (sys->tid_to_host) {
		RXCPL_INFO_RCH_SET_PRIO(rch, prio);
	} else {
		RXCPL_INFO_RCH_SET_PRIO(rch, 0);
	}
} /* bcm_rxcpl_info_sdu_data_fill() */

/* Upates SDU data in RCH in the following cases
 * - Host buffer release for dropped packets.
 * - Adjust data_offset and data_len for PKTFETCH, PKTCLASSIFY, NON-HWHDRCONV packets
 *   after PCI BUS stitching the payload.
 */
void
bcmpcie_rxcple_rch_update_sdu_data(haddr64_t * rch_haddr64, uint8 rch_sdu_idx,
	uint8 data_offset, uint16 data_len, uint32 host_pktid)
{
	int	rch_sdu_offset;
	uint16	sdu_data[2];	// bcmpcie_rxcple_rch_t::sdu.data_offset, data_len
	uint64	haddr_u64;

	ASSERT(rch_sdu_idx < rxcpl_info_sys_gp->max_rch_sdu_cnt);

	/* Prepare SDU host data */
	sdu_data[0] = data_offset;
	sdu_data[1] = data_len;
	rch_sdu_offset = BCMPCIE_RXCPLE_RCH_CMN_SIZE + (rch_sdu_idx * BCMPCIE_RXCPLE_RCH_SDU_SIZE);

	/* Unset Hi bit if High bit set */
	HADDR64_HI_SET(*rch_haddr64, HADDR64_HI(*rch_haddr64) & 0x7fffffff);

	HADDR64_TO_U64(*rch_haddr64, haddr_u64);
	haddr_u64 += rch_sdu_offset;

	RXCPL_DEBUG(("%s: RCH SDU update "HADDR64_FMT" sdu_idx[%d] "
		"data_offset[%d] data_len[%d] host_pktid[0x%x]\n", __FUNCTION__,
		HADDR_U64_VAL(haddr_u64), rch_sdu_idx, data_offset, data_len, host_pktid));

	sbtopcie_cpy((uintptr)&sdu_data, haddr_u64, 4, SBTOPCIE_DIR_D2H);
} /* bcmpcie_rxcple_rch_update_sdu_data() */

#if defined(HNDRCH_SW)
/* If D11MAC doesn't support RCH then SW driver transfers RCH to the headroom of
 * first SDU of a PDU using BME D2H user.
 * 4 BME engines are available so we allow pageout of multiple (max 4) RCHs
 * simultaneously. WLAN driver before releasing RCH pktid's from Reorder queue has to make sure
 * all RCH's are paged-out (bcm_rxcpl_info_rch_sync_all).
 */
void
bcm_rxcpl_info_pageout_rch(haddr64_t * rch_haddr64, bcmpcie_rxcple_rch_t * rxcple_rch)
{
	rxcpl_info_sys_t * sys = rxcpl_info_sys_gp;
	uint64	daddr_u64;
	uint64	haddr_u64;
	int	rch_size;

	ASSERT(sys->rch_to_host == TRUE);
	ASSERT(sys->bme.key_d2h != BME_INVALID);
	ASSERT(sys->bme.eng_idx[sys->bme.copy_iter] == BME_INVALID);
	ASSERT(sys->bme.rxcple_rch[sys->bme.copy_iter] == rxcple_rch);
	ASSERT(rxcple_rch->sdu_cnt <= sys->max_rch_sdu_cnt);

	/* Unset Hi bit if High bit set */
	HADDR64_HI_SET(*rch_haddr64, HADDR64_HI(*rch_haddr64) & 0x7fffffff);

	/* Get Host (src) buffer address */
	HADDR64_TO_U64(*rch_haddr64, haddr_u64);
	daddr_u64 = (uint64)(uintptr)rxcple_rch;

	if (rxcple_rch->sdu_cnt == sys->max_rch_sdu_cnt) {
		rch_size = sys->bcmpcie_rxcple_rch_size;
	} else {
		/* Reset HOST PKTID of last+1 sdu in an RCH.
		 * So, host driver (DHD) can break on the RCH without using sdu_cnt.
		 */
		rxcple_rch->sdu[rxcple_rch->sdu_cnt].host_pktid = HWA_HOST_PKTID_NULL;
		rch_size = BCMPCIE_RXCPLE_RCH_CMN_SIZE +
			((rxcple_rch->sdu_cnt + 1) * BCMPCIE_RXCPLE_RCH_SDU_SIZE);
	}

	RXCPL_DEBUG(("%s: RCH Host info pktid 0x%08x "HADDR64_FMT "\n", __FUNCTION__,
		rxcple_rch->sdu[0].host_pktid, HADDR_U64_VAL(haddr_u64)));

	/* Initiate BME copy of RCH */
	sys->bme.eng_idx[sys->bme.copy_iter] = bme_copy64(sys->osh, sys->bme.key_d2h,
		daddr_u64, haddr_u64, rch_size);
	sys->bme.active_cnt++;
	ASSERT(sys->bme.active_cnt <= sys->bme.engines);
	sys->bme.copy_iter = MODINC_POW2(sys->bme.copy_iter, BME_ENG_MAX);

	/* In both cases empty and full, copy_iter and sync_iter will be same.
	 * Any validation should be based on active_cnt.
	 */

} /* bcm_rxcpl_info_pageout_rch() */

void /* BME sync on all pending RCH pageouts */
bcm_rxcpl_info_rch_sync_all(void)
{
	rxcpl_info_sys_t * sys = rxcpl_info_sys_gp;

	ASSERT(sys->rch_to_host == TRUE);
	ASSERT(sys->bme.key_d2h != BME_INVALID);

	while (sys->bme.active_cnt) {
		ASSERT(sys->bme.eng_idx[sys->bme.sync_iter] != BME_INVALID);
		bme_sync_eng(sys->osh, sys->bme.eng_idx[sys->bme.sync_iter]);
		sys->bme.eng_idx[sys->bme.sync_iter] = BME_INVALID;
		sys->bme.active_cnt--;
		sys->bme.sync_iter = MODINC_POW2(sys->bme.sync_iter, BME_ENG_MAX);
	}

	/* There should be no in-progress RCH pageouts */
	ASSERT(sys->bme.copy_iter == sys->bme.sync_iter);
	return;

} /* bcm_rxcpl_info_rch_sync_all() */

/* Returns bcmpcie_rxcple_rch buffer from cache. Buffer is used to pageout RCH to headroom */
bcmpcie_rxcple_rch_t *
bcm_rxcpl_info_rxcple_rch_alloc(void)
{
	rxcpl_info_sys_t * sys = rxcpl_info_sys_gp;

	ASSERT(sys->rch_to_host == TRUE);

	if (sys->bme.active_cnt == sys->bme.engines) {
		/* No emply slots available; BME sync on oldest slot */
		ASSERT(sys->bme.eng_idx[sys->bme.sync_iter] != BME_INVALID);
		bme_sync_eng(sys->osh, sys->bme.eng_idx[sys->bme.sync_iter]);
		sys->bme.eng_idx[sys->bme.sync_iter] = BME_INVALID;
		ASSERT(sys->bme.active_cnt > 0);
		sys->bme.active_cnt--;
		sys->bme.sync_iter = MODINC_POW2(sys->bme.sync_iter, BME_ENG_MAX);
	}

	return (bcmpcie_rxcple_rch_t *)(sys->bme.rxcple_rch[sys->bme.copy_iter]);
} /* bcm_rxcpl_info_rxcple_rch_alloc() */

#endif /* HNDRCH_SW */
#endif /* HNDRCH */

/** Enqueue the RxCpl info to the tail. */
void
bcm_rxcpl_info_list_enqueue(rxcpl_info_list_t * list, rxcpl_info_t *rxcpl_info)
{
	uint32	count;

	ASSERT(rxcpl_info != NULL);

	if (list->head == NULL) {
		ASSERT(list->tail == NULL);
		list->head = rxcpl_info;
	} else {
		ASSERT(list->tail != NULL);
		RXCPL_INFO_SET_NEXT(list->tail, rxcpl_info);
	}

	count = 1;

	/* rxcpl_info might also be AMSDU chain. */
	while (RXCPL_INFO_NEXT(rxcpl_info) != NULL) {
		rxcpl_info = RXCPL_INFO_NEXT(rxcpl_info);
		count++;
	}

	list->tail = rxcpl_info;
	list->count += count;

	RXCPL_DEBUG(("%s: rxcpl_info_list: count %d\n", __FUNCTION__, list->count));
} /* bcm_rxcpl_info_list_enqueue() */

/** Enqueue the RxCpl info to the head. */
void
bcm_rxcpl_info_list_enqueue_head(rxcpl_info_list_t * list, rxcpl_info_t *rxcpl_info)
{
	ASSERT(rxcpl_info != NULL);
	ASSERT(RXCPL_INFO_NEXT(rxcpl_info) == NULL);

	if (list->tail == NULL) {
		ASSERT(list->head == NULL);
		list->tail = rxcpl_info;
	} else {
		ASSERT(list->head != NULL);
		RXCPL_INFO_SET_NEXT(rxcpl_info, list->head);
	}

	list->head = rxcpl_info;
	list->count ++;

	RXCPL_DEBUG(("%s: rxcpl_info_list: count %d\n", __FUNCTION__, list->count));
} /* bcm_rxcpl_info_list_enqueue_head() */

/* Dequeue a rxcpl_info at head from the list */
rxcpl_info_t *
bcm_rxcpl_info_list_dequeue(rxcpl_info_list_t * list)
{
	rxcpl_info_t * rxcpl_info;

	if (list->count == 0) {
		ASSERT(list->head ==  NULL);
		return NULL;
	}

	rxcpl_info = list->head;
	list->head = RXCPL_INFO_NEXT(rxcpl_info);
	RXCPL_INFO_SET_NEXT(rxcpl_info, NULL);
	list->count--;

	if (list->head == NULL) {
		list->tail = NULL;
		ASSERT(list->count == 0);
	}

	RXCPL_DEBUG(("%s: rxcpl_info_list: count %d\n", __FUNCTION__, list->count));
	return rxcpl_info;
} /* bcm_rxcpl_info_list_dequeue() */

/* Debug util: dump RxCpl info statistics.
 * In internal builds, audit the free list
 */
void
bcm_rxcpl_info_dump(void)
{
	rxcpl_info_sys_t * sys = rxcpl_info_sys_gp;
	rxcpl_info_pool_t * pool;
#ifdef BCMDBG
	rxcpl_info_t * rxcpl_info;
	uint32	free_cnt;
	uint16	rxcpl_id;
#endif /* BCMDBG */
	uint16	type;

	if (sys == NULL)
		return;

	RXCPL_ERROR(("bcm_rxcpl_info: CAP tid_to_host[%s] rch_to_host [%s]\n",
		sys->tid_to_host ? "TRUE" : "FALSE", sys->rch_to_host ? "TRUE" : "FALSE"));

	RXCPL_ERROR(("RxCpl info pools total[%d]\n", RXCPL_INFO_POOLS_NUM));

	/* Audit Setup RxCpl info pools */
	for (type = 0; type < RXCPL_INFO_POOLS_NUM; type++) {

		pool = sys->pool[type];
		if (pool == NULL) {
			RXCPL_ERROR(("\tpool[%s] is not enabled\n", __rxcpl_info_type_name[type]));
			continue;
		}

		RXCPL_ERROR(("\tpool[%s] depth[%d] avail[%d]\n",
			__rxcpl_info_type_name[type], pool->depth, pool->avail));

#ifdef BCMDBG
		rxcpl_info = pool->free_list;
		free_cnt = 0;

		while (rxcpl_info != NULL) {
			free_cnt++;

			rxcpl_id = RXCPL_INFO_RXCPL_ID(rxcpl_info);
			if ((rxcpl_id == 0) || (RXCPL_ID_GET_TYPE(rxcpl_id) != type) ||
				(RXCPL_ID_GET_TBL_IDX(rxcpl_id) >= pool->depth)) {
				RXCPL_ERROR(("\t\trxcpl_info with INVALID ID[%d] in freelist\n",
					rxcpl_id));
				continue;
			}

			if (free_cnt > pool->depth) {
				RXCPL_ERROR(("\t\tfree_cnt[%d] in free_list exceeding "
					"depth[%d] avail[%d]\n", free_cnt,
					pool->depth, pool->avail));
				break;
			}

			RXCPL_DEBUG(("\t\trxcpl_info[%p] rxcpl_id[%d]\n", rxcpl_info, rxcpl_id));
			rxcpl_info = RXCPL_INFO_NEXT(rxcpl_info);
		}

		if (free_cnt != pool->avail) {
			RXCPL_ERROR(("\t\tfree_cnt[%d] and avail[%d] doesn't match\n",
				free_cnt, pool->avail));
		}
#endif /* BCMDBG */
	}

	RXCPL_ERROR(("STATS: alloc_cnt[%d] free_cnt[%d] failures[%d]\n",
		sys->alloc_cnt, sys->free_cnt, sys->failures));

#if defined(HNDRCH)
	if (sys->rch_to_host) {
		RXCPL_ERROR(("RCH: max_rch_sdu_cnt[%d] bcmpcie_rxcple_rch_size[%d]\n",
			sys->max_rch_sdu_cnt, sys->bcmpcie_rxcple_rch_size));
#if defined(HNDRCH_SW)
		RXCPL_ERROR(("RCH_SW: BME key_d2h[%x] engines[%d]\n",
			sys->bme.key_d2h, sys->bme.engines));
#endif /* HNDRCH_SW */
	}
#endif /* HNDRCH */

	/* Dump D2H RxCpl drain statistics */
	RXCPL_ERROR(("D2H RxCPL DRAIN STATS: count[%d] avg[%dus] max[%dus] last[%dus]\n",
		sys->drain.poll_count, sys->drain.avg_time,
		sys->drain.max_time, sys->drain.last_time));

} /* bcm_rxcpl_info_dump() */

/* Print RxCpl info pool wise memory usage */
void
bcm_rxcpl_info_mem_print(int * rxcpl_info_mem)
{
	rxcpl_info_pool_t * pool;
	int	pool_mem;
	uint16	type;

	if (rxcpl_info_sys_gp == NULL) {
		*rxcpl_info_mem = 0;
		return;
	}

	*rxcpl_info_mem = sizeof(rxcpl_info_sys_t);

	for (type = 0; type < RXCPL_INFO_POOLS_NUM; type++) {

		pool = rxcpl_info_sys_gp->pool[type];
		if (pool == NULL) {
			continue;
		}
		pool_mem = sizeof(rxcpl_info_pool_t) + (pool->item_sz * pool->depth);
		printf("\tRxCpl info pool[%s] inuse %d/%d Pool memory: %d(%dK)",
			__rxcpl_info_type_name[type], pool->avail, pool->depth,
			pool_mem, KB(pool_mem));
		*rxcpl_info_mem += pool_mem;
#if defined(HNDRCH)
		if (type == RXCPL_INFO_TYPE_RCH) {
#if defined(HNDRCH_HW)
			if (g_rch_hw_en) {
				printf(" hw");
			} else
#endif
			{
				printf(" sw");
			}

			printf(" rch%d", rxcpl_info_sys_gp->max_rch_sdu_cnt);
		}
#endif /* HNDRCH */

		printf("\n");
	}

	printf("RxCpl Info system memory: %d(%dK)\n", *rxcpl_info_mem, KB(*rxcpl_info_mem));
} /* bcm_rxcpl_info_mem_print() */

void
bcm_rxcpl_info_drain_register(uint16 type, rxcpl_drain_cb_t cb, void *ctx)
{
	rxcpl_info_pool_t *pool;

	if (rxcpl_info_sys_gp == NULL || type >= RXCPL_INFO_POOLS_NUM)
		return;

	pool = rxcpl_info_sys_gp->pool[type];
	if (pool == NULL)
		return;

	/* setup cb */
	pool->drain_cb = cb;
	pool->drain_ctx = ctx;
} /* bcm_rxcpl_info_init() */

/* If D2H RxCpl WIs are not avaiable then WLAN driver will wait for Host to consume
 * and free some resources
 * For diagnostics, sampling the Dongle poll time (avg, max, last)
 */
void
bcm_rxcpl_info_drain_stats_upd(uint32 drain_time)
{
	rxcpl_info_sys_t * sys;
	uint64	sum_u64;

	sys = rxcpl_info_sys_gp;

	sum_u64 = sys->drain.sum + drain_time;
	if (sum_u64 > 0xFFFFFFFF) {
		/* SUM is exceeding u32 size. Reset and start fresh for avg */
		sys->drain.poll_count	= 0;
		sys->drain.sum		= 0;
	}

	sys->drain.poll_count++;
	sys->drain.sum += drain_time;
	sys->drain.avg_time = sys->drain.sum/sys->drain.poll_count;
	sys->drain.last_time = drain_time;
	if (sys->drain.max_time < drain_time) {
		sys->drain.max_time = drain_time;
	}

} /* bcm_rxcpl_info_drain_stats_upd() */
