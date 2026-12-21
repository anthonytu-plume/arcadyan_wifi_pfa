/*
 * RTE support for pktpool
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
* $Id: rte_pktpool.c 858172 2025-07-09 02:35:04Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <hnd_pktpool.h>
#include <rte_cons.h>
#include "rte_heap_priv.h"
#include "rte_pktpool_priv.h"
#include <hnd_cplt.h>
#ifdef BCMHWA
#include <hwa_export.h>
#endif

#ifdef BCMPKTPOOL
#if defined(RTE_CONS) && defined(BCMDBG_POOL)
static void
hnd_pool_dump(void *arg, int argc, char *argv[])
{
	pktpool_dbg_dump(pktpool_shared);
#ifdef BCMFRAGPOOL
	pktpool_dbg_dump(pktpool_shared_lfrag);
#endif /* BCMFRAGPOOL */
#ifdef BCMRXFRAGPOOL
	pktpool_dbg_dump(pktpool_shared_rxlfrag);
#endif /* BCMRXFRAGPOOL */
#ifdef UTXD_POOL
	pktpool_dbg_dump(pktpool_shared_utxd);
#endif /* UTXD_POOL */
#ifdef TAB_POOL
	pktpool_dbg_dump(pktpool_shared_tab);
#endif /* TAB_POOL */
}

static void
hnd_pool_notify(void *arg, int argc, char *argv[])
{
	pktpool_dbg_notify(pktpool_shared);
#ifdef BCMFRAGPOOL
	pktpool_dbg_notify(pktpool_shared_lfrag);
#endif /* BCMFRAGPOOL */
#ifdef BCMRXFRAGPOOL
	pktpool_dbg_notify(pktpool_shared_rxlfrag);
#endif /* BCMRXFRAGPOOL */
#ifdef UTXD_POOL
	pktpool_dbg_notify(pktpool_shared_utxd);
#endif /* UTXD_POOL */
#ifdef TAB_POOL
	pktpool_dbg_notify(pktpool_shared_tab);
#endif /* TAB_POOL */
}
#endif /* RTE_CONS && BCMDBG_POOL */

#define KB(bytes)	(((bytes) + 1023) / 1024)

#if defined(RTE_CONS) && !defined(BCM_BOOTLOADER)
static void
hnd_print_pooluse(void *arg, int argc, char *argv[])
{
	int tot_plen;
	int tot_overhead;
	uint inuse_size, inuse_overhead;

	tot_plen = 0;
	tot_overhead = 0;

	hnd_meminuse(&inuse_size, &inuse_overhead);

	pktpool_print_pooluse(pktpool_shared, "shared", LBUFSZ, &tot_plen, &tot_overhead);

#ifdef BCMFRAGPOOL
	pktpool_print_pooluse(pktpool_shared_lfrag, "Frag", LBUFFRAGSZ, &tot_plen, &tot_overhead);
#endif /* BCMFRAGPOOL */

#ifdef BCM_DHDHDR
#if !defined(BCM_DHDHDR_D3_DISABLE)
	if (d3_lfrag_buf_pool->inited) {
		int buflen_lf, overhead_lf;
		int n, m;

		/* D3_BUFFER */
		n = d3_lfrag_buf_pool->n_bufs;
		m = d3_lfrag_buf_pool->avail;
		buflen_lf = d3_lfrag_buf_pool->max_buf_bytes * n;
		overhead_lf = (d3_lfrag_buf_pool->max_buf_bytes + LFBUFSZ) * n;

		tot_plen = tot_plen + buflen_lf;
		tot_overhead = tot_overhead + overhead_lf;

		printf("\tIn use D3_BUF pool %d(%d): %d(%dK), w/oh: %d(%dK)\n",
			n, m,
			buflen_lf, KB(buflen_lf),
			overhead_lf, KB(overhead_lf));
	}
#endif /* !BCM_DHDHDR_D3_DISABLE */
#if !defined(BCM_DHDHDR_D11_DISABLE)
	if (d11_lfrag_buf_pool->inited) {
		int buflen_lf, overhead_lf;
		int n, m;

		/* D11_BUFFER */
		n = d11_lfrag_buf_pool->n_bufs;
		m = d11_lfrag_buf_pool->avail;
		buflen_lf = d11_lfrag_buf_pool->max_buf_bytes * n;
		overhead_lf = (d11_lfrag_buf_pool->max_buf_bytes + LFBUFSZ) * n;

		tot_plen = tot_plen + buflen_lf;
		tot_overhead = tot_overhead + overhead_lf;

		printf("\tIn use D11_BUF pool %d(%d): %d(%dK), w/oh: %d(%dK)\n",
			n, m,
			buflen_lf, KB(buflen_lf),
			overhead_lf, KB(overhead_lf));
	}
#endif /* !BCM_DHDHDR_D11_DISABLE */
#endif /* BCM_DHDHDR */

#ifdef BCMRXFRAGPOOL
	pktpool_print_pooluse(pktpool_shared_rxlfrag, "RX Frag", LBUFFRAGSZ,
		&tot_plen, &tot_overhead);
#endif /* BCMRXFRAGPOOL */

#ifdef UTXD_POOL
	pktpool_print_pooluse(pktpool_shared_utxd, "UTXD", LBUFMGMTSZ, &tot_plen, &tot_overhead);
#endif /* UTXD_POOL */

#ifdef TAB_POOL
	pktpool_print_pooluse(pktpool_shared_tab, "TAB", LBUFMGMTSZ, &tot_plen, &tot_overhead);
#endif /* TAB_POOL */

	/* Display RxCpl pool info */
	{
		int rxcpl_info_mem;
		bcm_rxcpl_info_mem_print(&rxcpl_info_mem);
		tot_plen = tot_plen + rxcpl_info_mem;
	}

#ifdef BCMHWA
	hwa_print_pooluse(hwa_dev);
#endif

	/* Display total inuse info */
	printf("\tIn use - pools : %d(%dK), w/oh: %d(%dK)\n",
		inuse_size - (tot_plen), KB(inuse_size - (tot_plen)),
		(inuse_size + inuse_overhead) - (tot_overhead),
		KB((inuse_size + inuse_overhead) - (tot_overhead)));
}
#endif /* RTE_CONS && !BCM_BOOTLOADER */

/** initializes several packet pools and allocates packets within these pools */
int
BCMATTACHFN(rte_pktpool_init)(osl_t *osh)
{
	int err;

	if ((err = hnd_pktpool_init(osh)) != BCME_OK) {
		goto fail;
	}

#if defined(RTE_CONS) && !defined(BCM_BOOTLOADER)
#ifdef BCMDBG_POOL
	if (!hnd_cons_add_cmd("d", hnd_pool_notify, 0) ||
	    !hnd_cons_add_cmd("p", hnd_pool_dump, 0)) {
		err = BCME_NOMEM;
		goto fail;
	}
#endif
	if (!hnd_cons_add_cmd("pu", hnd_print_pooluse, 0)) {
		err = BCME_NOMEM;
		goto fail;
	}
#endif /* RTE_CONS && !BCM_BOOTLOADER */

	return BCME_OK;

fail:
	return err;
}
#endif /* BCMPKTPOOL */
