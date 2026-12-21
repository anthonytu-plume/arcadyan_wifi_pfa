/*
 * +--------------------------------------------------------------------------+
 * MLC HW to SW status messaging over PCIe with Pager at destination.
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
 * $Id: mlc_h2s.c 879434 2026-09-23 01:42:26Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * +--------------------------------------------------------------------------+
 */
#include <typedefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcm_context.h>
#ifdef DONGLEBUILD
#include <bcmhme.h>
#endif /* DONGLEBUILD */
#include <wlc.h>
#include <wlc_sts_xfer.h>
#include <d11_cfg.h>
#include <mlc_lib.h>
#include <siutils.h>

static bool   mlc_isr_h2s_top(uint32 intstatus, void *cbdata);
static uint32 mlc_handler_h2s(uint32 intstatus, void *cbdata);

static bool mlc_h2s_process_cb(mlc_pgr_t * pgr, void * status_msg,
                   uint32 msg_idx, void * cbdata);

#if defined(MLC_REBIND)
static void mlc_h2s_reset(mlc_h2s_t * h2s, uint8 apix, uint8 svc_idx);
#endif /* MLC_REBIND */

/*
 * +--------------------------------------------------------------------------+
 *  H2S device driver debug routines
 * +--------------------------------------------------------------------------+
 */

// Debug printing of enums
static const char * __mlc_h2s_svc_name[MLC_H2S_SVC_MAX + 1] =
    { "PHYRXPKT", "TXULTRIG", "RATE_SEL", "TXSTATUS", "INVALID" };
static const char *
_mlc_h2s_svc_name(const uint32 svc_idx)
{
	return (svc_idx < MLC_H2S_SVC_MAX) ?
		__mlc_h2s_svc_name[svc_idx] : __mlc_h2s_svc_name[MLC_H2S_SVC_MAX];
} // _mlc_h2s_svc_name

uintptr __mlc_h2s_static(void);
uintptr // avoid compiler warns of static: may be used in dumps, error, trace
__mlc_h2s_static(void)
{
	return (uintptr)_mlc_h2s_svc_name(MLC_H2S_SVC_MAX);
} // __mlc_h2s_static

#if defined(MLC_DUMP_BUILD)
static void // Dump a WLAN Protocol context for a given H2S service
BCMPAGEABLEFN(_mlc_h2s_svc_dump)(uint8 svc_idx, mlc_h2s_svc_t * h2s_svc, struct bcmstrbuf * b)
{
	if (h2s_svc == NULL) return;
	MLC_BPRINT(b, "    %u SVC " MLC_CB_FMT " %s\n", svc_idx,
		(uintptr)h2s_svc->cbfunc, h2s_svc->cbdata,
		_mlc_h2s_svc_name(svc_idx));
} // _mlc_h2s_svc_dump

static void // Dump a H2S producer end
BCMPAGEABLEFN(_mlc_h2s_prod_dump)(uint8 svc_idx, mlc_h2s_prod_t * h2s_prod, uint8 self_unit,
                        struct bcmstrbuf * b)
{
	if (h2s_prod == NULL) return;
	MLC_BPRINT(b, "  [PROD] %s_%s h2s_regs %p ring[%u x %u]\n"
		"           daddr32 0x%08x" HADDR64_FMT "\n",
		_mlc_h2s_svc_name(svc_idx), mlc_ap_name(self_unit), h2s_prod->h2s_regs,
		h2s_prod->elem_size, h2s_prod->elems_max,
		h2s_prod->lmac_daddr32, HADDR_U64_VAL(h2s_prod->haddr_u64));

} // _mlc_h2s_prod_dump

static void // Dump a H2S consumer end
BCMPAGEABLEFN(_mlc_h2s_cons_dump)(mlc_h2s_cons_t * h2s_cons, struct bcmstrbuf * b)
{
	if (h2s_cons == NULL) return;
	MLC_BPRINT(b, "  [CONS] %s_%s h2s_regs %p pgr_mem %p bitpos %u\n",
		_mlc_h2s_svc_name(h2s_cons->svc_idx), mlc_ap_name(h2s_cons->src_unit),
		h2s_cons->h2s_regs, h2s_cons->pgr_mem, h2s_cons->bitpos);
#ifdef DONGLEBUILD
	mlc_pgr_dump(&h2s_cons->pgr, b);
#endif /* DONGLEBUILD */
	MLC_STATS_EXPR(MLC_BPRINT(b, "           :STATS: xfers %u\n",
		h2s_cons->stats.xfers));
	MLC_STATS_ZERO(h2s_cons->stats.xfers);
} // _mlc_h2s_cons_dump

void // Dump the driver state and H2S block registers
BCMPAGEABLEFN(mlc_h2s_dump)(mlc_h2s_t * h2s, struct bcmstrbuf * b,
             bool verbose, bool regs_dump, uint32 h2s_bitmap)
{
	uint32      apix, svc_idx;
	mlc_dev_t * dev = MLC_DEV(h2s); // audits h2s pointer
	MLC_BPRINT(b, MLC_FMT
		"enab_bitmap 0x%04x\n"
		"           pgr_mem %p total prod %u cons %u\n",
		MLC_VAL(dev, MLC_H2S), h2s->enab_bitmap,
		h2s->cons_mem, h2s->prod_tot, h2s->cons_tot);
	for (svc_idx = 0; svc_idx < MLC_H2S_SVC_MAX; ++svc_idx) {
		_mlc_h2s_svc_dump(svc_idx, &h2s->svc[svc_idx], b);
	}
	for (svc_idx = 0; svc_idx < MLC_H2S_SVC_MAX; ++svc_idx) {
		_mlc_h2s_prod_dump(svc_idx, &h2s->prod[svc_idx],
		                   dev->mlo_unit, b);
		_mlc_h2s_cons_dump(h2s->cons[0][svc_idx], b);
	}
	MLC_BPRINT(b, "\n");
	for (apix = 1; apix < dev->max_unit; ++apix) {
		for (svc_idx = 0; svc_idx < MLC_H2S_SVC_MAX; ++svc_idx) {
			_mlc_h2s_cons_dump(h2s->cons[apix][svc_idx], b);
		}
	}
#if defined(MLC_REGS_DUMP_BUILD)
	if (regs_dump) mlc_h2s_regs_dump(h2s, b, h2s_bitmap);
#endif
	MLC_BPRINT(b, "\n");
} // mlc_h2s_dump

void
mlc_h2s_ring_hexdump(struct mlc_dev *dev, struct bcmstrbuf * b, uint32 svc_idx)
{
#if !defined(DONGLEBUILD)
	mlc_h2s_t      * h2s;
	mlc_h2s_prod_t * h2s_prod;

	if (dev == MLC_DEV_NULL)
		return;

	MLC_ASSERT(svc_idx < MLC_H2S_SVC_MAX);

	h2s = &dev->h2s;
	h2s_prod = &h2s->prod[svc_idx];

	if (h2s_prod && h2s_prod->haddr_va_u64) {
		uint8  * host_ring_ptr;
		uint32   host_ring_sz;

		host_ring_ptr = (uint8 *)(uintptr)h2s_prod->haddr_va_u64;
		host_ring_sz = h2s_prod->elems_max * h2s_prod->elem_size;
		OSL_CACHE_INV(dev->osh, (void *)host_ring_ptr, host_ring_sz);

		MLC_BPRINT(b, MLC_FMT "  [PROD] %s_%s h2s_regs %p ring[%u x %u]\n"
			"    daddr32 0x%08x" HADDR64_FMT "\n",
			MLC_VAL(dev, MLC_H2S), _mlc_h2s_svc_name(svc_idx),
			mlc_ap_name(dev->mlo_unit), h2s_prod->h2s_regs,
			h2s_prod->elem_size, h2s_prod->elems_max,
			h2s_prod->lmac_daddr32, HADDR_U64_VAL(h2s_prod->haddr_u64));

		if (b) {
			uint nbytes, offset = 0;

			while (host_ring_sz) {
				nbytes = MIN(host_ring_sz, 16);
				bcm_bprintf(b, "  %04x: ", offset);
				bcm_bprhex(b, NULL, TRUE, host_ring_ptr, nbytes);
				offset += nbytes;
				host_ring_ptr += nbytes;
				host_ring_sz -= nbytes;
			}
		} else {
			prhex(NULL, host_ring_ptr, host_ring_sz);
		}
	}
#endif /* !DONGLEBUILD */
} // mlc_h2s_ring_hexdump

#endif /* MLC_DUMP_BUILD */

#if defined(MLC_REGS_DUMP_BUILD)
#define MLC_BPR_REG_H2S_PGR(b, _PGR_) \
	MLC_BPR_REG(b, _PGR_, mem_base_l); \
	MLC_BPR_REG(b, _PGR_, cfg); \
	MLC_BPR_REG(b, _PGR_, slot_ctrl[0]); \
	MLC_BPR_REG(b, _PGR_, slot_ctrl[1]); \
	MLC_BPR_REG(b, _PGR_, slot_status[0]); \
	MLC_BPR_REG(b, _PGR_, slot_status[1]); \

void
BCMPAGEABLEFN(mlc_h2s_regs_dump)(mlc_h2s_t * h2s, struct bcmstrbuf * b, uint32 h2s_bitmap)
{
	uint32          ap, i;
	mlc_dev_t     * dev    = MLC_DEV(h2s); // audits h2s pointer
	mlc_regs_t    * regs   = dev->regs;

	MLC_BPRINT(b,
		MLC_FMT "h2s_regs %p size %u offset 0x%04x h2s_bitmap 0x%04x\n",
		MLC_VAL(dev, MLC_H2S), regs->h2s, (uint32)sizeof(regs->h2s),
		(uint32)OFFSETOF(mlc_regs_t, h2s), (uint16)h2s_bitmap);

	for (ap = 0; ap < dev->max_unit; ++ap)
	{
		for (i = 0; i < MLC_H2S_MAX; ++i)
		{
			if ((h2s_bitmap & MLC_H2S_BITMAP(ap, i)) == 0U) continue;

			MLC_BPRINT(b,
				"  [%u][%u] [%p] size %u offset 0x%04x h2s_bitmap 0x%04x\n",
				ap, i, &regs->h2s[ap][i], (uint32)sizeof(mlc_h2s_regs_t),
				(uint32)OFFSETOF(mlc_regs_t, h2s[ap][i]), MLC_H2S_BITMAP(ap, i));
			MLC_BPR_REG(b, h2s[ap][i], cfg);
			MLC_BPR_REG(b, h2s[ap][i], ctl);
			MLC_BPR_REG(b, h2s[ap][i], sts);
			MLC_BPR_REG(b, h2s[ap][i], debug);
			MLC_BPR_REG(b, h2s[ap][i], da_base_lo);
			MLC_BPR_REG(b, h2s[ap][i], da_base_hi);
			MLC_BPR_REG(b, h2s[ap][i], size);
			MLC_BPR_REG(b, h2s[ap][i], wridx);
			MLC_BPR_REG(b, h2s[ap][i], rdidx);
			MLC_BPR_REG(b, h2s[ap][i], dma_template);
			MLC_BPR_REG(b, h2s[ap][i], sa_base_lo);
			MLC_BPR_REG(b, h2s[ap][i], sa_base_hi);
			MLC_BPR_REG(b, h2s[ap][i], peer_reg_rdidx_lo);
			MLC_BPR_REG(b, h2s[ap][i], peer_reg_rdidx_hi);
			MLC_BPR_REG(b, h2s[ap][i], peer_reg_wridx_lo);
			MLC_BPR_REG(b, h2s[ap][i], peer_reg_wridx_hi);
			// mem_base_l, cfg, slot_ctrl[], slot_status[]
			MLC_BPR_REG_H2S_PGR(b, h2s[ap][i].pgr);
		} // iterate MLC_H2S_MAX
	} // iterate dev->max_unit

} // mlc_h2s_regs_dump
#endif /* MLC_REGS_DUMP_BUILD */

/*
 * +--------------------------------------------------------------------------+
 *  H2S device driver bringup routines
 * +--------------------------------------------------------------------------+
 */

int // Configure a producer end LMAC status ring attribute
BCMATTACHMLOFN(mlc_h2s_prod_config)(void *_dev, uint32 svc_idx,
               uint32 elem_size, uint32 elems_max, uint32 lmac_daddr32)
{
	mlc_h2s_prod_t  * h2s_prod;
	mlc_dev_t * dev = (mlc_dev_t *)_dev;
	mlc_h2s_t * h2s = &dev->h2s;

	MLC_AUDIT_DEV(dev);
	MLC_TRACE((MLC_FMT "Configure Producer %u. %s "
		"elem size %u max %u lmac daddr32 0x%08x\n", MLC_H2S_VAL, svc_idx,
		_mlc_h2s_svc_name(svc_idx), elem_size, elems_max, lmac_daddr32));
	MLC_ASSERT(svc_idx < MLC_H2S_SVC_MAX);
	MLC_ASSERT((elem_size != 0) && (elems_max != 0) && (lmac_daddr32 != 0));

	h2s_prod                = &h2s->prod[svc_idx];
	h2s_prod->elem_size     = elem_size;
	h2s_prod->elems_max     = elems_max;
	h2s_prod->lmac_daddr32  = lmac_daddr32;
	// haddr_u64 is allocated using MLC_HOST_ALLOC during bind phase.
	// h2s_regs is setup during bind phase

	return BCME_OK;
} // mlc_h2s_prod_config

int // Configure the consumer end with a WLAN status handler callback
BCMATTACHMLOFN(mlc_h2s_cons_config)(void *_dev, uint32 svc_idx, int budget,
               mlc_h2s_svc_cb_t svc_cbfunc, void * svc_cbdata)
{
	mlc_dev_t * dev     = (mlc_dev_t *)_dev;
	mlc_h2s_t * h2s     = &dev->h2s;

	MLC_AUDIT_DEV(dev);
	MLC_TRACE((MLC_FMT "Register %u. %s" MLC_CB_FMT " budget %u\n",
		MLC_H2S_VAL, svc_idx, _mlc_h2s_svc_name(svc_idx),
		(uintptr)svc_cbfunc, svc_cbdata, budget));
	MLC_ASSERT(svc_idx < MLC_H2S_SVC_MAX);
	// On MAP, same callback invoked for all producing AAPs
	h2s->svc[svc_idx].cbfunc    = svc_cbfunc;
	h2s->svc[svc_idx].cbdata    = svc_cbdata;
	h2s->svc[svc_idx].budget    = (budget == 0) ? 1 : budget;

	return BCME_OK;
} // mlc_h2s_cons_config

/* Consume available TxStatus messages in H2S ring
 * return TRUE if more messages are available to process.
 */
bool
mlc_h2s_txs_consume(void *_dev, uint32 mlo_unit)
{
	mlc_dev_t     * dev  = (mlc_dev_t *)_dev;
	mlc_h2s_t     * h2s  = &dev->h2s;
	mlc_pgr_t     * pgr;
	mlc_h2s_cons_t* h2s_cons;
	uint32          svc_idx = MLC_H2S_SVC_TXSTATUS;
	int            more;

	h2s_cons = h2s->cons[mlo_unit][svc_idx];
	ASSERT(h2s_cons != NULL);
	pgr      = &h2s_cons->pgr;

	more = mlc_local_consume(dev, pgr, (uint32)(~0U), mlc_h2s_process_cb, h2s);

#ifdef DONGLEBUILD
	if (more && (pgr->pending_msg == NULL)) {
		MLC_ERROR(("%s apix %d svc_idx %d Not all status units consumed more %u\n",
			__FUNCTION__, mlo_unit, svc_idx, more));
		MLC_ASSERT(pgr->pending_msg != NULL);
	}
#endif /* DONGLEBUILD */

	return more ? TRUE : FALSE;
} // mlc_h2s_txs_consume

#define MLC_H2S_RECLAIM_LOOP	16

int // Reclaim and free messages in H2S ring
mlc_h2s_cons_reclaim(void *_dev, uint32 svc_idx, bool reinit)
{
	mlc_dev_t     * dev  = (mlc_dev_t *)_dev;
	mlc_h2s_t     * h2s  = &dev->h2s;
	mlc_regs_t    * regs = dev->regs;
	mlc_ring_t    * ring;
	mlc_pgr_t     * pgr;
	mlc_h2s_cons_t* h2s_cons;
	haddr64_t       peer_haddr64;
	uint32          apix, loop_count;
	uint32          busy, curstate, status_count;
	uint32          h2s_v32;
	bool            h2s_ring_full = FALSE;
	bool		more = FALSE;
	bool		fatal = FALSE;

	MLC_INFO((MLC_FMT "reclaim svc_idx %d reinit %d\n",
		MLC_H2S_VAL, svc_idx, reinit));

	ASSERT(dev->state >= mlc_state_ready_e);

h2s_dma_pend:
	/* Poll Debug registers of all MLO APs */
	FOREACH_MLO_AP(dev, apix) {

		h2s_cons = h2s->cons[apix][svc_idx];
		if (h2s_cons == NULL) continue;

		ring       = &h2s_cons->ring;

		/* Get peer MLC H2S debug register address and translate. */
		if (apix != dev->mlo_unit) {
			uint32 u32;
			mlo_ipc_ap_t *mlo_ipc_ap_peer;

			mlo_ipc_ap_peer = dev->mlo_ipc_ap_peer[apix];
			u32 = (mlo_ipc_ap_peer->mlc_apb_base + OFFSETOF(mlc_regs_t,
				h2s[MLC_H2S_REGS_PROD][svc_idx].debug));
			HADDR64_LO_SET(peer_haddr64, u32);
			HADDR64_HI_SET(peer_haddr64, 0); // Hi address is 0 for mlc_apb_base
		}

		loop_count = 0;
		do {
			/* Poll debug_reg of producer to make sure no H2S DMA is in progress */
			if (apix == dev->mlo_unit) {
				h2s_v32 = MLC_RD_REG_NAME(MLC_H2S, regs,
						h2s[MLC_H2S_REGS_PROD][svc_idx], debug);
			} else {
				// Poll producer's-(AAP) debug register using MLC mailbox
				mlc_access(dev, apix, mlc_access_rd_e, mlc_addr_reg_e,
					peer_haddr64, &h2s_v32, (uint32)~0U);
			}

			curstate = BCM_GBF(h2s_v32, MLC_H2S_DEBUG_START_CURSTATE);
			status_count = BCM_GBF(h2s_v32, MLC_H2S_DEBUG_NUM_STATUS_COUNT);

			busy = (curstate > 1) | (status_count != 0);

			MLC_INFO(("apix %d svc_idx %d Polling debug_reg <%u:%u>\n",
				apix, svc_idx, curstate, status_count));

			MLC_RING_CONS_GET_WR(ring); // Refresh SW state's WR index from HW

			if (MLC_RING_IS_FULL(ring)) {
				h2s_ring_full = TRUE;
				break;
			}

			OSL_DELAY(1);
		} while (busy && (++loop_count != MLC_FSM_IDLE_POLLLOOP));

		if (loop_count >= MLC_FSM_IDLE_POLLLOOP) {
			MLC_ERROR(("%s apix %d svc_idx %d  STATE is not idle <%u:%u>\n",
				__FUNCTION__, apix, svc_idx, curstate, status_count));
			fatal = TRUE;
		}
	}

	loop_count = 0;

h2s_consume_continue:

	/* Consume status units from H2S rings of all MLO APs */
	FOREACH_MLO_AP(dev, apix) {

		h2s_cons = h2s->cons[apix][svc_idx];
		if (h2s_cons == NULL) continue;

		pgr        = &h2s_cons->pgr;

#if defined(WL_MLO)
		/* MLO NCONS TxStatus processing need special handling
		 * - Reordering
		 * - Dongle Resource availability
		 * - Partial TxStatus processing
		 * - SPP scheduling
		 */
		if (svc_idx == MLC_H2S_SVC_TXSTATUS) {
			more |= wlc_sts_xfer_txs_mn_reclaim(h2s->svc[svc_idx].cbdata, apix);
		} else
#endif /* WL_MLO */
		/* Consume all Messages; No budget */
		if (mlc_local_consume(dev, pgr, (uint32)(~0U), mlc_h2s_process_cb, h2s)) {
			more = TRUE;
		}
	}

	if (more) {
		if ((++loop_count) >= MLC_H2S_RECLAIM_LOOP) {
			MLC_ERROR((MLC_FMT "wl%d: %s: ALL MLC Status units are not consumed\n",
				MLC_H2S_VAL, dev->ap_unit, __FUNCTION__));
			MLC_ASSERT(0);
			fatal = TRUE;
		} else {
			more = FALSE;
			goto h2s_consume_continue;
		}
	} else if (h2s_ring_full) {
		/* H2S DMA in progress; Wait for DMA done and process new messages */
		h2s_ring_full = FALSE;
		goto h2s_dma_pend;
	}

	/* Reset H2S service only for reinit */
	if (reinit) {
	}

	if (fatal) {
		MLC_ERROR(("wl%d: %s HAMMERING fatal txs err\n",
			dev->ap_unit, __FUNCTION__));
		WL_ASSERT(0, dev->osh);
		wlc_check_assert_type((wlc_info_t *)dev->wlc, WL_REINIT_RC_INV_TX_STATUS);
		return BCME_ERROR;
	}

	return BCME_OK;
} // mlc_h2s_cons_reclaim

int // Attach a H2S device driver for the MLC Core's H2S sub block
BCMATTACHFN(mlc_h2s_attach)(mlc_dev_t * dev, mlc_h2s_t * h2s)
{
	int bcme        = BCME_OK;

	MLC_ASSERT(dev == MLC_DEV(h2s));
	h2s->dev        = dev;

	MLC_TRACE((MLC_FMT "ATTACH BGN\n", MLC_H2S_VAL));

	/* Register handler for top level MLC H2S interface update interrupt
	 * (@see mlc_isr_h2s_top).
	 */
	mlc_intr_register_and_enable(dev->osh, MLC_INTR_SYS,
		MLC_TOP_SYS_INTMASK_H2S_MASK, mlc_isr_h2s_top, h2s, NULL, NULL);

	/* Register handler for MLC H2S write index update interrupts (@see mlc_handler_h2s). */
	mlc_intr_register_ex(dev->osh, MLC_INTR_H2S, MLC_TOP_H2S_INTMASK_WR_MASK,
		NULL, NULL, mlc_handler_h2s, h2s, SCHEDULER_DEFAULT_INT_PRIORITY,
		SCHEDULER_DEFAULT_INT_QUOTA, NULL, INTR_HANDLER_FLAG_UPDATE);

	MLC_TRACE((MLC_FMT "ATTACH END %s\n", MLC_H2S_VAL, bcme ? "KO" : "OK"));

	return bcme;
} // mlc_h2s_attach

void
mlc_h2s_unbind_mlo_ipc(mlc_h2s_t * h2s)
{
	mlc_dev_t      * dev		    = h2s->dev;
	mlo_ipc_t      * mlo_ipc	    = dev->mlo_ipc;
	mlo_ipc_ap_t   * mlo_ipc_ap_self    = dev->mlo_ipc_ap_self;
	mlc_h2s_cons_t * h2s_cons;
#if defined(DONGLEBUILD)
	uint32           pgr_mem_size;
#endif /* DONGLEBUILD */
	uint32           cons_mem_size;
	uint8            self_unit          = dev->mlo_unit;
	bool             IS_MAP;
	uint32           svc_idx, ap, ap_total;
#if defined(MLC_REBIND)
	uint32           v32;

	BCM_REFERENCE(v32);
#endif /* MLC_REBIND */

	mlc_intr_disable(dev->osh, MLC_INTR_H2S, MLC_TOP_H2S_INTMASK_WR_MASK);

	dev->h2s.enab_bitmap = 0;

	if (self_unit == MLC_UNIT_MAP) {
		IS_MAP              = TRUE;
		ap_total            = mlo_ipc->sys.mlo_total; // MAP consumes from all
	} else {
		IS_MAP              = FALSE;
		ap_total            = 1;
	}

	for (svc_idx = 0; svc_idx < h2s->prod_tot; ++svc_idx)
	{
		mlc_h2s_prod_t    * h2s_prod;
		uint32              ring_mem_size;

		// Allocate Boot Host Memory for the producer end rings in DDR
		h2s_prod            = &h2s->prod[svc_idx];
		ring_mem_size       = h2s_prod->elem_size * h2s_prod->elems_max;
		if (ring_mem_size == 0) {
			continue;
		}
		MLC_IPC_RING_FREE(dev, mlo_ipc_ap_self->h2s_sts[svc_idx], h2s->buf[svc_idx],
			ring_mem_size);
		h2s_prod->h2s_regs = NULL;
	}

	if (h2s->cons_tot == 0) {
		return;
	}

	h2s_cons                = (mlc_h2s_cons_t*)h2s->cons_mem;

	if (! IS_MAP)
	{
		if (h2s->prod[MLC_H2S_SVC_RATE_SEL].elem_size == 0) {
			goto mlc_h2s_cons_svc_free_done;
		}
#if defined(DONGLEBUILD)
		pgr_mem_size        = 2 * h2s->prod[MLC_H2S_SVC_RATE_SEL].elem_size;
		ASSERT(h2s_cons);
		if (h2s_cons->pgr_mem) {
			MFREE(dev->osh, h2s_cons->pgr_mem, pgr_mem_size);
			h2s_cons->pgr_mem = NULL;
		}
#endif /* DONGLEBUILD */

#if defined(MLC_REBIND)
		v32 = MLC_RD_REG_NAME(MLC_H2S, dev->regs, h2s[0][MLC_H2S_SVC_RATE_SEL], cfg);
		if (BCM_GBIT(v32, MLC_H2S_CFG_MODULEEN)) {
			mlc_h2s_reset(h2s, 0, MLC_H2S_SVC_RATE_SEL);
		}
#endif /* MLC_REBIND */

		h2s->cons[self_unit][MLC_H2S_SVC_RATE_SEL] = NULL;
	} else {
		for (ap = 0; ap < ap_total; ++ap)
		{
			for (svc_idx = 0; svc_idx < MLC_H2S_SVC_MAX; ++svc_idx)
			{
				if (ap != MLC_UNIT_MAP) {
					if (svc_idx == MLC_H2S_SVC_RATE_SEL)
						continue;
				}

				if (h2s->prod[svc_idx].elem_size == 0) {
					++h2s_cons;
					continue;
				}
#if defined(DONGLEBUILD)
				pgr_mem_size        = 2 * h2s->prod[svc_idx].elem_size;
				ASSERT(h2s_cons);
				if (h2s_cons->pgr_mem) {
					MFREE(dev->osh, h2s_cons->pgr_mem, pgr_mem_size);
					h2s_cons->pgr_mem = NULL;
				}
#endif /* DONGLEBUILD */

#if defined(MLC_REBIND)
				v32 = MLC_RD_REG_NAME(MLC_H2S, dev->regs, h2s[ap][svc_idx], cfg);
				if (BCM_GBIT(v32, MLC_H2S_CFG_MODULEEN)) {
					mlc_h2s_reset(h2s, ap, svc_idx);
				}
#endif /* MLC_REBIND */

				h2s->cons[ap][svc_idx] = NULL;
				++h2s_cons;
			} // iterate svc_idx
		} // iterate ap_total
	}

mlc_h2s_cons_svc_free_done:
	if (h2s->cons_mem) {
		cons_mem_size       = sizeof(mlc_h2s_cons_t) * h2s->cons_tot;
		MFREE(dev->osh, h2s->cons_mem, cons_mem_size);
		h2s->cons_mem = NULL;
	}
}

int
BCMATTACHFN(mlc_h2s_detach)(mlc_h2s_t * h2s)
{
	mlc_h2s_unbind_mlo_ipc(h2s);

	return BCME_OK;
}

/*
 * +--------------------------------------------------------------------------+
 *  H2S device driver BIND self to MLO IPC
 * +--------------------------------------------------------------------------+
 */

static int // Helper routine invoked during BIND phase to bind a consumer ring
BCMATTACHMLOFN(_mlc_h2s_bind_cons)(mlc_h2s_t * h2s,
    mlc_h2s_cons_t * h2s_cons, uint8 src_unit, uint8 svc_idx)
{
#if defined(DONGLEBUILD)
	mlc_dev_t * dev     = h2s->dev;

#if defined(MLC_REBIND)
	if (dev->state == mlc_state_rebind_e) {
		MLC_ASSERT(h2s_cons->pgr_mem != NULL);
	} else
#endif /* MLC_REBIND */
	{
		uint32 pgr_mem_size;

		pgr_mem_size = 2 * h2s->prod[svc_idx].elem_size;
		h2s_cons->pgr_mem = MALLOCZ(dev->osh, pgr_mem_size);
		if (h2s_cons->pgr_mem == NULL) {
			MLC_ERROR((MLC_FMT "malloc size %u failure\n",
			           MLC_H2S_VAL, pgr_mem_size));
			MLC_ASSERT(h2s_cons->pgr_mem != NULL);
			return BCME_NOMEM;
		}
	}
#endif /* DONGLEBUILD */

	h2s_cons->src_unit  = src_unit;
	h2s_cons->svc_idx   = svc_idx;

	// h2s_cons->ring structure setup during link phase

	return BCME_OK;
} // _mlc_h2s_bind_cons

int // Allocate resources and bind self to MLO IPC
BCMATTACHMLOFN(mlc_h2s_bind_mlo_ipc)(mlc_h2s_t * h2s, mlo_ipc_t * mlo_ipc)
{
	bool             IS_MAP;
	mlc_h2s_cons_t * h2s_cons;
	uint32           cons_mem_size;
	uint8            svc_idx, ap, ap_total;

	int              bcme               = BCME_OK; // BCM Error Code
	mlc_dev_t      * dev                = MLC_DEV(h2s); // h2s->dev
	uint8            self_unit          = dev->mlo_unit;
	mlo_ipc_ap_t   * mlo_ipc_ap_self    = dev->mlo_ipc_ap_self;

	// AAP's PHYRXPKT, TXULTRIG and TXSTATUS are consumed on MAP
	const uint32 h2s_aap_2_map_max  = 3;

	MLC_TRACE((MLC_FMT "BIND BGN\n", MLC_H2S_VAL));

#if defined(MLC_REBIND)
	if (dev->state != mlc_state_bind_e) {
		MLC_TRACE((MLC_FMT "BIND END prod %u cons %u\n",
			MLC_H2S_VAL, h2s->prod_tot, h2s->cons_tot));
		return bcme;
	}
#endif /* MLC_REBIND */

	/*
	 * MAP: Produce        [PHYRXPKT TXULTRIG RATE_SEL TXSTATUS] = 4
	 *      Consume self's [PHYRXPKT TXULTRIG RATE_SEL TXSTATUS] = 4
	 *      Consume AAP's  [PHYRXPKT TXULTRIG]                   + (2 x (#AAPs))
	 * AAP: Produce        [PHYRXPKT TXULTRIG RATE_SEL]          = 3
	 *      Consume self's [RATE_SEL]                            = 1
	 */
	if (self_unit == MLC_UNIT_MAP) {
		IS_MAP              = TRUE;
		ap_total            = mlo_ipc->sys.mlo_total; // MAP consumes from all
		h2s->prod_tot       = MLC_H2S_SVC_MAX;
		h2s->cons_tot       = h2s->prod_tot // Consume all 4 MAP's H2S
		                    + (h2s_aap_2_map_max * (ap_total - 1));
	} else {
		IS_MAP              = FALSE;
		ap_total            = 1;
		h2s->prod_tot       = MLC_H2S_SVC_MAX;
		h2s->cons_tot       = 1; // AAP consumes ONLY local AAP's RATE_SEL
	}

#if defined(MLC_REBIND)
	if (dev->state == mlc_state_rebind_e) {
		MLC_ASSERT(h2s->cons_mem != NULL);
	} else
#endif /* MLC_REBIND */
	{
		cons_mem_size       = sizeof(mlc_h2s_cons_t) * h2s->cons_tot;
		h2s->cons_mem       = MALLOCZ(dev->osh, cons_mem_size);

		if (h2s->cons_mem == NULL) {
			MLC_ERROR((MLC_FMT "malloc size %u failure\n",
			           MLC_H2S_VAL, cons_mem_size));
			MLC_ASSERT(h2s->cons_mem != NULL);
			bcme = BCME_NOMEM;
			goto mlc_h2s_bind_mlo_ipc_fault;
		}
	}

	// Setup H2S Producer end. On MAP prod_tot = 4. On AAP prod_tot = 3
	for (svc_idx = 0; svc_idx < h2s->prod_tot; ++svc_idx)
	{
		mlc_h2s_prod_t    * h2s_prod;
		uint32              ring_mem_size;

		// Allocate Boot Host Memory for the producer end rings in DDR
		h2s_prod            = &h2s->prod[svc_idx];
		ring_mem_size       = h2s_prod->elem_size * h2s_prod->elems_max;

		if (ring_mem_size == 0) {
			MLC_ERROR(("WARNING >> " MLC_FMT "Producer %u. "
				"%s_%s is not configured\n",
				MLC_H2S_VAL, svc_idx, _mlc_h2s_svc_name(svc_idx),
				mlc_ap_name(self_unit)));
			continue;
		}

#if defined(MLC_REBIND)
		if (dev->state != mlc_state_rebind_e)
#endif /* MLC_REBIND */
		{
			/* Using HME default align requirements.
			 * MLO IPC doesn't use S2P private window so no need of any boundary limits
			 */
			MLC_IPC_RING_ALLOC(dev, mlo_ipc_ap_self->h2s_sts[svc_idx],
				h2s->buf[svc_idx], ring_mem_size,
				PCIE_IPC_HME_ALIGN_BITS, 0, MLC_H2S,
				h2s_prod->elem_size, h2s_prod->elems_max);
		}

		HADDR64_TO_U64(mlo_ipc_ap_self->h2s_sts[svc_idx].haddr64,
			h2s_prod->haddr_u64);
		HADDR64_TO_U64(mlo_ipc_ap_self->h2s_sts[svc_idx].haddr64_va,
			h2s_prod->haddr_va_u64);

		// Producer always uses mlc_regs::h2s[MLC_H2S_REGS_PROD][svc_idx]
		h2s_prod->h2s_regs  = &dev->regs->h2s[MLC_H2S_REGS_PROD][svc_idx];
	} // iterate h2s->prod_tot

	// Setup H2S Consumer end
	h2s_cons                = (mlc_h2s_cons_t*)h2s->cons_mem;

	// On AAP: a single local consumer exists, i.e. MLC_H2S_SVC_RATE_SEL
	if (! IS_MAP)
	{
		if (h2s->prod[MLC_H2S_SVC_RATE_SEL].elem_size == 0) {
			MLC_ERROR(("WARNING >> " MLC_FMT "Consumer %u. "
				"%s_%s is not configured\n",
				MLC_H2S_VAL, MLC_H2S_SVC_RATE_SEL,
				_mlc_h2s_svc_name(MLC_H2S_SVC_RATE_SEL),
				mlc_ap_name(self_unit)));
			goto mlc_h2s_bind_mlo_ipc_done;
		}

		if (_mlc_h2s_bind_cons(h2s, h2s_cons, self_unit,
		                       MLC_H2S_SVC_RATE_SEL)) {
			goto mlc_h2s_bind_mlo_ipc_fault;
		}
		h2s_cons->bitpos    = MLC_H2S_INT_BITPOS(0, MLC_H2S_SVC_RATE_SEL);
		h2s_cons->h2s_regs  = &dev->regs->h2s[MLC_H2S_REGS_PROD][MLC_H2S_SVC_RATE_SEL];
		h2s->cons[self_unit][MLC_H2S_SVC_RATE_SEL] = h2s_cons;
		goto mlc_h2s_bind_mlo_ipc_done;
	}

	// On MAP: Consume 4 rings from MAP::prod and consume 3 rings per AAP
	for (ap = 0; ap < ap_total; ++ap)
	{
		// Consume 4 rings from MAP
		// Consume 3  rings per AAP
		for (svc_idx = 0; svc_idx < MLC_H2S_SVC_MAX; ++svc_idx)
		{
			if (ap != MLC_UNIT_MAP) {
				if (svc_idx == MLC_H2S_SVC_RATE_SEL)
					continue;
			}

			if (h2s->prod[svc_idx].elem_size == 0) {
				MLC_ERROR(("WARNING >> " MLC_FMT "Consumer %u. "
					"%s_%s is not configured\n",
					MLC_H2S_VAL, svc_idx, _mlc_h2s_svc_name(svc_idx),
					mlc_ap_name(ap)));
				++h2s_cons;
				continue;
			}

			if (_mlc_h2s_bind_cons(h2s, h2s_cons, ap, svc_idx)) {
				goto mlc_h2s_bind_mlo_ipc_fault;
			}
			h2s_cons->bitpos    = MLC_H2S_INT_BITPOS(ap, svc_idx);
			h2s_cons->h2s_regs  = &dev->regs->h2s[ap][svc_idx];
			h2s->cons[ap][svc_idx] = h2s_cons;
			++h2s_cons;
		} // iterate svc_idx
	} // iterate ap_total

mlc_h2s_bind_mlo_ipc_done:

	// Update the h2s_rings_tot
	mlo_ipc_ap_self->h2s_rings_tot  = h2s->prod_tot;

	MLC_TRACE((MLC_FMT "BIND END prod %u cons %u\n",
		MLC_H2S_VAL, h2s->prod_tot, h2s->cons_tot));

	return bcme;

mlc_h2s_bind_mlo_ipc_fault:

	// BHM for DDR resident rings leaked
#if defined(DONGLEBUILD)
	// Free each H2S consumer's pgr_mem
	for (ap = 0; ap < dev->max_unit; ++ap) {
		for (svc_idx = 0; svc_idx < h2s->prod_tot; ++svc_idx) {
			h2s_cons = h2s->cons[ap][svc_idx];
			if (h2s_cons->pgr_mem  != NULL) {
				uint32 pgr_mem_size;
				pgr_mem_size        = 2 * h2s->prod[svc_idx].elem_size;
				MFREE(dev->osh, h2s_cons->pgr_mem, pgr_mem_size);
				h2s_cons->pgr_mem   = NULL;
			}
		}
	}
#endif /* DONGLEBUILD */

	// Free memory for table of H2S consumers
	if (h2s->cons_mem  != NULL) {
		memset(h2s->cons, 0, sizeof(h2s->cons));
		cons_mem_size   = sizeof(mlc_h2s_cons_t) * h2s->cons_tot;
		MFREE(dev->osh, h2s->cons_mem, cons_mem_size);
		h2s->cons_mem   = NULL;
	}

	MLC_TRACE((MLC_FMT "BIND FAULT %d\n", MLC_H2S_VAL, bcme));
	return bcme;
} // mlc_h2s_bind_mlo_ipc

#if defined(MLC_REBIND)
static void
mlc_h2s_reset(mlc_h2s_t * h2s, uint8 apix, uint8 svc_idx)
{
	mlc_dev_t      * dev                = MLC_DEV(h2s); // h2s->dev
	mlc_regs_t     * regs               = dev->regs;
	uint32           v32;
	int              poll_loop;

	/* MLC_STATUS_CFG: set suspend[16] */
	v32 = MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], cfg);
	v32 |= BCM_SBIT(MLC_H2S_CFG_SUSPEND);
	MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], cfg, v32);

	/* MLC_STATUS_STS: polling pageinstate[15:12] until 0 */
	poll_loop = 10000;
	v32 = MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], sts);
	while ((BCM_GBF(v32, MLC_H2S_STS_PAGEINSTATE) != 0) &&
		(poll_loop-- > 0)) {
		OSL_DELAY(1);
		v32 = MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], sts);
	};
	MLC_ASSERT(BCM_GBF(v32, MLC_H2S_STS_PAGEINSTATE) == 0);

	/* Only producer needs to check the MLC_STATUS_DEBUG register */
	if (apix == 0) {
		/* MLC_STATUS_DEBUG: polling start_curstate[3:0] until 1 and
		 *                   polling num_status_count[13:4] until 0
		 */
		poll_loop = 10000;
		v32 = MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], debug);
		while ((BCM_GBF(v32, MLC_H2S_DEBUG_START_CURSTATE) != 1) &&
			(BCM_GBF(v32, MLC_H2S_DEBUG_NUM_STATUS_COUNT) != 0) &&
			(poll_loop-- > 0)) {
			OSL_DELAY(1);
			v32 = MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], debug);
		};
		MLC_ASSERT((BCM_GBF(v32, MLC_H2S_DEBUG_START_CURSTATE) == 1) &&
			(BCM_GBF(v32, MLC_H2S_DEBUG_NUM_STATUS_COUNT) == 0));
	}

	/* MLC_STATUS_CFG: clear suspend[16] */
	v32 = MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], cfg);
	v32 = BCM_CBIT(v32, MLC_H2S_CFG_SUSPEND);
	MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], cfg, v32);
	MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], cfg);
	OSL_DELAY(1);

	/* MLC_STATUS_CFG: clear moduleEn[0] */
	v32 = BCM_CBIT(v32, MLC_H2S_CFG_MODULEEN);
	MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], cfg, v32);
	MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], cfg);
	OSL_DELAY(1);

	/* Confirm rd/wr indices are reset to 0 by HW */
	v32 = MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], wridx);
	if (v32 != 0) {
		MLC_PRINT("wl%d: %s: [%u][%u] wridx 0x%08x\n",
			dev->ap_unit, __FUNCTION__, apix, svc_idx, v32);
#if defined(MLC_REGS_DUMP_BUILD)
		mlc_h2s_regs_dump(h2s, NULL, (1 << svc_idx));
#endif /* MLC_REGS_DUMP_BUILD */
		MLC_ASSERT(0);
	}

	v32 = MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], rdidx);
	if (v32 != 0) {
		MLC_PRINT("wl%d: %s: [%u][%u] rdidx 0x%08x\n",
			dev->ap_unit, __FUNCTION__, apix, svc_idx, v32);
#if defined(MLC_REGS_DUMP_BUILD)
		mlc_h2s_regs_dump(h2s, NULL, (1 << svc_idx));
#endif /* MLC_REGS_DUMP_BUILD */
		MLC_ASSERT(0);
	}
}
#endif /* MLC_REBIND */

/*
 * +--------------------------------------------------------------------------+
 *  H2S device driver LINK to peer's MLO IPC
 * +--------------------------------------------------------------------------+
 */

int // Link to peer AP's MLO IPC
BCMATTACHMLOFN(mlc_h2s_link_mlo_ipc)(mlc_h2s_t * h2s, mlo_ipc_t * mlo_ipc)
{
	uint8            peer_unit, svc_idx, apix; // iterators
	uint32           v32, elem_size, elems_max, defintmask;
	uint32           addr_lo, addr_hi;
	uint64           ring_haddr_u64;
	mlc_pgr_t      * pgr;
	mlc_h2s_cons_t * h2s_cons;
	mlc_h2s_prod_t * h2s_prod;
	mlc_h2s_regs_t * h2s_regs;
	char             name[MLC_RING_NAME_SIZE];

	mlc_dev_t      * dev                = MLC_DEV(h2s); // h2s->dev
	uint8            self_unit          = dev->mlo_unit;
	mlo_ipc_ap_t   * mlo_ipc_ap_self    = dev->mlo_ipc_ap_self;
	mlo_ipc_ap_t   * mlo_ipc_ap_map     = dev->mlo_ipc_ap_peer[MLC_UNIT_MAP];
	mlc_regs_t     * regs               = dev->regs;
	uint32           h2s_regs_bitmap    = 0U;

	MLC_TRACE((MLC_FMT "LINK BGN\n", MLC_H2S_VAL));

	apix           = MLC_H2S_REGS_PROD; // MAP and AAP: regs[0][..]
	peer_unit      = self_unit; // producer & consumer on same AP, peer is self

	// Setup mlc_regs::h2s[0][svc_idx] as producer and consumer op_role
	for (svc_idx = 0; svc_idx < MLC_H2S_SVC_MAX; ++svc_idx)
	{
		h2s_prod                = &h2s->prod[svc_idx];
		h2s_regs                = h2s_prod->h2s_regs;
		if (h2s_regs == NULL) { // AAPs do not have legacy TxStatus
			MLC_ERROR(("WARNING >> " MLC_FMT "Consumer %u. "
				"%s_%s is not configured\n", MLC_H2S_VAL,
				svc_idx, _mlc_h2s_svc_name(svc_idx),
				mlc_ap_name(self_unit)));
			continue;
		}

		elem_size               = mlo_ipc_ap_self->h2s_sts[svc_idx].elem_size;
		elems_max               = mlo_ipc_ap_self->h2s_sts[svc_idx].elems_max;

		h2s_cons                = h2s->cons[self_unit][svc_idx];

#if defined(MLC_REBIND)
		if (dev->state == mlc_state_active_e) {
			h2s->enab_bitmap |= MLC_H2S_BITMAP(apix, svc_idx);
			if (h2s_cons != NULL) {
				h2s_regs_bitmap  |= MLC_H2S_REGS_BITMAP(apix, svc_idx);
			}
			continue;
		}

		/* Reset MLC H2S if H2S module was enabled (rebind) */
		v32 = MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], cfg);
		if (BCM_GBIT(v32, MLC_H2S_CFG_MODULEEN)) {
			mlc_h2s_reset(h2s, apix, svc_idx);
		}
#endif /* MLC_REBIND */

		// If consumer is present, need to configure pager too
		if (h2s_cons != NULL) // consumer shares mlc_regs::h2s[0][svc_idx]
		{
			pgr                 = &h2s_cons->pgr;

			// Producer and Consumer uses the same mlc_regs::h2s[0][svc_idx]
			MLC_ASSERT(h2s_prod->h2s_regs == h2s_cons->h2s_regs);
#if defined(DONGLEBUILD)
			MLC_ASSERT(h2s_cons->pgr_mem  != NULL);
#endif /* DONGLEBUILD */
			snprintf(name, MLC_RING_NAME_SIZE - 1, "%s_%s",
				_mlc_h2s_svc_name(svc_idx), mlc_ap_name(self_unit));
			name[MLC_RING_NAME_SIZE - 1] = '\0';
#if defined(DONGLEBUILD)
			HADDR64_TO_U64(mlo_ipc_ap_self->h2s_sts[svc_idx].haddr64,
				ring_haddr_u64);
#else /* ! DONGLEBUILD */
			HADDR64_TO_U64(mlo_ipc_ap_self->h2s_sts[svc_idx].haddr64_va,
				ring_haddr_u64);
#endif /* ! DONGLEBUILD */
			mlc_ring_init(&h2s_cons->ring, name, elem_size, elems_max,
				ring_haddr_u64, &h2s_regs->wridx, &h2s_regs->rdidx);

			// Setup the Pager
			pgr->ring           = &h2s_cons->ring;
			pgr->peer_unit      = peer_unit;
			pgr->ring_id        = svc_idx;
			pgr->wc_validation  = FALSE;
#if defined(DONGLEBUILD)
			pgr->op_mode        = mlc_pgr_op_mode_autonomous_e;
			if (MLCREV_IS(dev->corerev, MLC_COREREV1)) {
				pgr->op_mode = mlc_pgr_op_mode_directed_e;
			}
#else /* ! DONGLEBUILD */
			pgr->op_mode = mlc_pgr_op_mode_disabled_e;
#endif /* ! DONGLEBUILD */
			pgr->op_role        = mlc_pgr_op_role_prodcons_e;
			pgr->slot_iter      = 0U;

			v32 = BCM_SBF(pgr->op_mode, MLC_H2S_PGR_CFG_OP_MODE)
			    | BCM_SBF(mlc_pgr_op_role_prodcons_e, MLC_H2S_PGR_CFG_OP_ROLE);
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], pgr.cfg, v32);

			pgr->slot_ctrl[0]   = MLC_PGR_MSG_VACATE;
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx],
			                pgr.slot_ctrl[0], pgr->slot_ctrl[0]);

			pgr->slot_ctrl[1]   = MLC_PGR_MSG_VACATE;
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx],
			                pgr.slot_ctrl[1], pgr->slot_ctrl[1]);

			pgr->slot_status[0] = MLC_PGR_IN_DMAXFER;
			pgr->slot_status[1] = MLC_PGR_IN_DMAXFER;

#if defined(DONGLEBUILD)
			pgr->slot_mem[0]    = h2s_cons->pgr_mem;
			pgr->slot_mem[1]    = (void*)((uintptr)pgr->slot_mem[0]
			                    + h2s_cons->ring.elem_size);

			v32 = (uintptr)h2s_cons->pgr_mem;
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx],
			                pgr.mem_base_l, OSL_SLICE1_V2A(dev->osh, 0, v32));
#endif /* ! DONGLEBUILD */
			pgr->regs           = &h2s_regs->pgr;

			if (MLCREV_LT(dev->corerev, MLC_COREREV9)) {
				addr_lo = mlo_ipc_ap_self->mlc_axi_base;
				MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx],
				                peer_reg_wridx_lo, addr_lo);
				MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx],
				                peer_reg_wridx_hi, 0);
			}
		}
		else // h2s_cons == NULL
		{
			// Consumer for AAP's PHYRXPKT, TXULTRIG and TXSTATUS
			// are on MAP.
			MLC_ASSERT(self_unit != MLC_UNIT_MAP);
			MLC_ASSERT(svc_idx != MLC_H2S_SVC_RATE_SEL);

			// On producer AAP, need to forward the wridx to consumer on MAP
			v32 = (mlo_ipc_ap_map->mlc_apb_base +
				OFFSETOF(mlc_regs_t, h2s[self_unit][svc_idx].wridx));

			// Compute the BAR address of wridx_lo
			if (mlc_sbtopcie_translate(dev, MLC_UNIT_MAP, v32,
				&addr_hi, &addr_lo, sizeof(uint32)) != BCME_OK) {
				MLC_ASSERT(0);
				return BCME_ERROR;
			}

			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx],
			                peer_reg_wridx_lo, addr_lo);
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx],
			                peer_reg_wridx_hi, addr_hi);

			v32 = BCM_SBF(mlc_pgr_op_role_producer_e, MLC_H2S_PGR_CFG_OP_ROLE);
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], pgr.cfg, v32);
		}

		// Source address is LMAC's FIFO
		MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], sa_base_lo,
		                h2s_prod->lmac_daddr32);
		MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], sa_base_hi, 0);
		// Destination address is base address of circular ring in Host
		MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], da_base_lo,
				U64_TO_LO32(h2s_prod->haddr_u64));
		v32 = U64_TO_HI32(h2s_prod->haddr_u64);
#if !defined(DONGLEBUILD)
		if (BUSTYPE(dev->sih->bustype) == SI_BUS) {
			/* do not translate */
		} else
#endif /* !defined(DONGLEBUILD) */
		{
			v32 = MLC_HOSTADDR64_HI32(v32);
		}
		MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], da_base_hi, v32);
		// Setup the dma_template
		v32 = (0U
			| BCM_SBIT(MLC_H2S_DMA_TEMPLATE_DMAPCIEDESCTEMPLATEPERDESCWC)
			| BCM_SBIT(MLC_H2S_DMA_TEMPLATE_PIESADESCTEMPLATENOTPCIE)
			| BCM_SBIT(MLC_H2S_DMA_TEMPLATE_PIEDADESCTEMPLATECOHERENT)
			| BCM_SBIT(MLC_H2S_DMA_TEMPLATE_PIEDADESCTEMPLATEPERDESCWC));
#if !defined(DONGLEBUILD)
		if (BUSTYPE(dev->sih->bustype) == SI_BUS) {
			v32 |= BCM_SBIT(MLC_H2S_DMA_TEMPLATE_PIEDADESCTEMPLATENOTPCIE);
		}
#endif /* !defined(DONGLEBUILD) */

		MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], dma_template, v32);

		MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], size, elems_max);

		{
			uint32 elem_size_lo10, elem_size_hi3;
			elem_size_lo10  = BCM_GBF(elem_size, MLC_H2S_ELEM_SIZE_LO10);
			elem_size_hi3   = BCM_GBF(elem_size, MLC_H2S_ELEM_SIZE_HI3);
			v32 = MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], ctl);
			v32 = BCM_CBF(v32, MLC_H2S_CTL_LAZYCOUNT);
			v32 = BCM_CBF(v32, MLC_H2S_CTL_MACSTATUSSIZE);
			v32 |= BCM_SBF(1, MLC_H2S_CTL_LAZYCOUNT)
			     | BCM_SBF(elem_size_lo10, MLC_H2S_CTL_MACSTATUSSIZE);
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], ctl, v32);
			v32 = MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], cfg);
			v32 = BCM_CBF(v32, MLC_H2S_CFG_MACSTATUSSIZE_HI);
			v32 |= BCM_SBF(elem_size_hi3, MLC_H2S_CFG_MACSTATUSSIZE_HI)
			     |  BCM_SBIT(MLC_H2S_CFG_MODULEEN); // H2S set#X ENABLED

			if (MLCREV_GE(dev->corerev, MLC_COREREV9)) {
				v32 |= BCM_SBIT(MLC_H2S_CFG_SEPARATE_WFC);
				/*
				 * Option 1 - Keep the txs in LMAC shm.
				 * Option 2 - HWA holds off the write idx update.
				 * Set MLC_H2S_CFG_WRITECOMMIT_EN and
				 * MLC_H2S_CFG_WAIT4CMIT_DONE to use Option2.
				 */
				if (svc_idx == MLC_H2S_SVC_TXSTATUS) {
					v32 |= BCM_SBIT(MLC_H2S_CFG_WRITECOMMIT_EN);
					v32 |= BCM_SBIT(MLC_H2S_CFG_WAIT4CMIT_DONE);
				}
			}
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], cfg, v32);
		}

		h2s->enab_bitmap |= MLC_H2S_BITMAP(apix, svc_idx);

		if (h2s_cons != NULL) {
			h2s_regs_bitmap  |= MLC_H2S_REGS_BITMAP(apix, svc_idx);
		}

	} // iterate svc_idx in mlc_regs::h2s[0][svc_idx]

	if (self_unit != MLC_UNIT_MAP)
		goto mlc_h2s_link_mlo_ipc_done;

	// MAP is consumer of all AAP's h2s[apix = 1, 2, 3][H2S PHYRXPKT, TXULTRIG]
	// +TXSTATUS in DMLO

	for (apix = 1; apix < mlo_total(dev); apix++)
	{
		// Producer is a peer AAP. Fetch peer's configuration from mlo_ipc_ap
		mlo_ipc_ap_t * mlo_ipc_ap_peer;

		if (!MLO_UNIT_IS_ACTIVE(dev, apix) &&
			!MLO_UNIT_IS_PEND_ACTIVE(dev, apix)) {
			continue;
		}

		peer_unit               = apix; // Consumer on MAP, producer is apix
		mlo_ipc_ap_peer         = dev->mlo_ipc_ap_peer[peer_unit];
		MLC_ASSERT(mlo_ipc_ap_peer != NULL);

		for (svc_idx = 0; svc_idx < MLC_H2S_SVC_MAX; ++svc_idx)
		{
			if (svc_idx == MLC_H2S_SVC_RATE_SEL)
				continue;

#if defined(MLC_REBIND)
			if ((dev->state == mlc_state_active_e) &&
				MLO_UNIT_IS_ACTIVE(dev, apix)) {
				h2s->enab_bitmap |= MLC_H2S_BITMAP(apix, svc_idx);
				h2s_regs_bitmap  |= MLC_H2S_REGS_BITMAP(apix, svc_idx);
				continue;
			}
#endif /* MLC_REBIND */

			h2s_cons            = h2s->cons[apix][svc_idx];
			elem_size           = mlo_ipc_ap_peer->h2s_sts[svc_idx].elem_size;
			elems_max           = mlo_ipc_ap_peer->h2s_sts[svc_idx].elems_max;

			if ((h2s_cons == NULL) || (elem_size == 0) || (elems_max == 0)) {
				MLC_ERROR(("WARNING >> " MLC_FMT "Consumer %u. "
					"%s_%s is not configured\n", MLC_H2S_VAL,
					svc_idx, _mlc_h2s_svc_name(svc_idx),
					mlc_ap_name(apix)));
				continue;
			}

#if defined(MLC_REBIND)
			/* Reset MLC H2S if H2S module was enabled (rebind) */
			v32 = MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], cfg);
			if (BCM_GBIT(v32, MLC_H2S_CFG_MODULEEN)) {
				mlc_h2s_reset(h2s, apix, svc_idx);
			}
#endif /* MLC_REBIND */
			MLC_ASSERT(h2s_cons != NULL);
			h2s_regs            = h2s_cons->h2s_regs;
			MLC_ASSERT(h2s_regs != NULL);
#if defined(DONGLEBUILD)
			MLC_ASSERT(h2s_cons->pgr_mem != NULL);
#endif /* DONGLEBUILD */
			pgr                 = &h2s_cons->pgr;

			snprintf(name, MLC_RING_NAME_SIZE - 1, "%s_%s",
				_mlc_h2s_svc_name(svc_idx), mlc_ap_name(apix));
			name[MLC_RING_NAME_SIZE - 1] = '\0';

#if defined(DONGLEBUILD)
			HADDR64_TO_U64(mlo_ipc_ap_peer->h2s_sts[svc_idx].haddr64,
				ring_haddr_u64);
#else /* ! DONGLEBUILD */
			HADDR64_TO_U64(mlo_ipc_ap_peer->h2s_sts[svc_idx].haddr64_va,
				ring_haddr_u64);
#endif /* ! DONGLEBUILD */
			mlc_ring_init(&h2s_cons->ring, name, elem_size, elems_max,
				ring_haddr_u64, &h2s_regs->wridx, &h2s_regs->rdidx);

			// Setup the Pager
			pgr->ring           = &h2s_cons->ring;
			pgr->peer_unit      = peer_unit; // consumer's peer mlo unit
			pgr->ring_id        = svc_idx;
			pgr->wc_validation  = FALSE;
#ifdef DONGLEBUILD
			pgr->op_mode        = mlc_pgr_op_mode_autonomous_e;
#else /* ! DONGLEBUILD */
			pgr->op_mode        = mlc_pgr_op_mode_disabled_e;
#endif /* ! DONGLEBUILD */
			pgr->op_role        = mlc_pgr_op_role_consumer_e;
			pgr->slot_iter      = 0U;

			v32 = BCM_SBF(pgr->op_mode, MLC_H2S_PGR_CFG_OP_MODE)
			    | BCM_SBF(mlc_pgr_op_role_consumer_e, MLC_H2S_PGR_CFG_OP_ROLE);
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], pgr.cfg, v32);

			pgr->slot_ctrl[0]   = MLC_PGR_MSG_VACATE;
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx],
			                pgr.slot_ctrl[0], pgr->slot_ctrl[0]);

			pgr->slot_ctrl[1]   = MLC_PGR_MSG_VACATE;
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx],
			                pgr.slot_ctrl[1], pgr->slot_ctrl[1]);

			pgr->slot_status[0] = MLC_PGR_IN_DMAXFER;
			pgr->slot_status[1] = MLC_PGR_IN_DMAXFER;
#if defined(DONGLEBUILD)
			pgr->slot_mem[0]    = h2s_cons->pgr_mem;
			pgr->slot_mem[1]    = (void*)((uintptr)pgr->slot_mem[0]
			                    + h2s_cons->ring.elem_size);

			v32 = (uintptr)h2s_cons->pgr_mem;
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx],
			                pgr.mem_base_l, OSL_SLICE1_V2A(dev->osh, 0, v32));
#endif /* DONGLEBUILD */
			pgr->regs           = &h2s_regs->pgr;

			// MAP's consumer needs to forward the rdidx to producing AAP
			v32 = (mlo_ipc_ap_peer->mlc_apb_base +
				OFFSETOF(mlc_regs_t, h2s[MLC_H2S_REGS_PROD][svc_idx].rdidx));

			// Compute the BAR address of rdidx_lo
			if (mlc_sbtopcie_translate(dev, peer_unit, v32,
				&addr_hi, &addr_lo, sizeof(uint32)) != BCME_OK) {
				MLC_ASSERT(0);
				return BCME_ERROR;
			}

			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx],
			                peer_reg_rdidx_lo, addr_lo);
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx],
			                peer_reg_rdidx_hi, addr_hi);

			// Setup Pager's source memory. da_base: status Queue in TCM/host
			v32 = HADDR64_LO(mlo_ipc_ap_peer->h2s_sts[svc_idx].haddr64);
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx],
			                da_base_lo, v32);
			v32 = HADDR64_HI(mlo_ipc_ap_peer->h2s_sts[svc_idx].haddr64);
#if !defined(DONGLEBUILD)
			if (BUSTYPE(dev->sih->bustype) == SI_BUS) {
				/* do not set PCIE flag */
			} else
#endif /* !defined(DONGLEBUILD) */
			{
				v32 = MLC_HOSTADDR64_HI32(v32);
			}
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], da_base_hi, v32);

			// Setup the dma_template
			v32 = (0U
				| BCM_SBIT(MLC_H2S_DMA_TEMPLATE_DMAPCIEDESCTEMPLATEPERDESCWC)
				| BCM_SBIT(MLC_H2S_DMA_TEMPLATE_PIEDADESCTEMPLATECOHERENT)
				| BCM_SBIT(MLC_H2S_DMA_TEMPLATE_PIESADESCTEMPLATENOTPCIE)
				| BCM_SBIT(MLC_H2S_DMA_TEMPLATE_PIEDADESCTEMPLATEPERDESCWC));
#if !defined(DONGLEBUILD)
			if (BUSTYPE(dev->sih->bustype) == SI_BUS) {
				v32 |= BCM_SBIT(MLC_H2S_DMA_TEMPLATE_PIEDADESCTEMPLATENOTPCIE);
			}
#endif /* !defined(DONGLEBUILD) */
			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], dma_template,
			                v32);

			MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], size, elems_max);

			{
				uint32 elem_size_lo10, elem_size_hi3;
				elem_size_lo10  = BCM_GBF(elem_size, MLC_H2S_ELEM_SIZE_LO10);
				elem_size_hi3   = BCM_GBF(elem_size, MLC_H2S_ELEM_SIZE_HI3);
				v32 = MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], ctl);
				v32 = BCM_CBF(v32, MLC_H2S_CTL_LAZYCOUNT);
				v32 = BCM_CBF(v32, MLC_H2S_CTL_MACSTATUSSIZE);
				v32 |= BCM_SBF(1, MLC_H2S_CTL_LAZYCOUNT)
				     | BCM_SBF(elem_size_lo10, MLC_H2S_CTL_MACSTATUSSIZE);
				MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], ctl, v32);
				v32 = MLC_RD_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], cfg);
				v32 = BCM_CBF(v32, MLC_H2S_CFG_MACSTATUSSIZE_HI);
				v32 |= BCM_SBF(elem_size_hi3, MLC_H2S_CFG_MACSTATUSSIZE_HI)
				     |  BCM_SBIT(MLC_H2S_CFG_MODULEEN); // H2S set#X ENABLED

				if (MLCREV_GE(dev->corerev, MLC_COREREV9)) {
					v32 |= BCM_SBIT(MLC_H2S_CFG_SEPARATE_WFC);
					/*
					 * Option 1 - Keep the txs in LMAC shm.
					 * Option 2 - HWA holds off the write idx update.
					 * Set MLC_H2S_CFG_WRITECOMMIT_EN and
					 * MLC_H2S_CFG_WAIT4CMIT_DONE to use Option2.
					 */
					if (svc_idx == MLC_H2S_SVC_TXSTATUS) {
						v32 |= BCM_SBIT(MLC_H2S_CFG_WRITECOMMIT_EN);
						v32 |= BCM_SBIT(MLC_H2S_CFG_WAIT4CMIT_DONE);
					}
				}
				MLC_WR_REG_NAME(MLC_H2S, regs, h2s[apix][svc_idx], cfg, v32);
			}

			h2s->enab_bitmap |= MLC_H2S_BITMAP(apix, svc_idx);

			h2s_regs_bitmap  |= MLC_H2S_REGS_BITMAP(apix, svc_idx);

		} // iterate MLC_H2S_SVC_TXULTRIG
	} // iterate dev->max_unit

mlc_h2s_link_mlo_ipc_done:

	// Only WR Index Update Interrupt is enabled.
	// Mailbox Pager DMA Done is not enabled as Polling scheme is used.
	defintmask = BCM_SBF(h2s_regs_bitmap, MLC_TOP_H2S_INTMASK_WR)
	//		| BCM_SBF(h2s_regs_bitmap, MLC_TOP_H2S_INTMASK_MB)
			| 0U;
	if (defintmask) {
		mlc_intr_enable(dev->osh, MLC_INTR_H2S, defintmask);
	}

	MLC_TRACE((MLC_FMT "LINK END enab_bitmap 0x%04x defintmask 0x%08x\n",
		MLC_H2S_VAL, h2s->enab_bitmap, defintmask));

	return BCME_OK;

} // mlc_h2s_link_mlo_ipc

static bool // Process a message through the consumer IPC and handoff to service
mlc_h2s_process_cb(mlc_pgr_t * pgr, void * status_msg,
                   uint32 msg_idx, void * cbdata)
{
	uint8           svc_idx     = pgr->ring_id;
	mlc_h2s_t     * h2s         = (mlc_h2s_t*)cbdata;
	mlc_h2s_svc_t * svc         = &h2s->svc[svc_idx];
	bool            consumed;

	MLC_TRACE((MLC_FMT "process %s %s %p %u\n",
		MLC_H2S_VAL, _mlc_h2s_svc_name(svc_idx), mlc_ap_name(pgr->peer_unit),
		status_msg, msg_idx));

	consumed = svc->cbfunc(svc_idx, pgr->peer_unit, svc->cbdata, status_msg);

	MLC_STATS_EXPR({
		mlc_h2s_cons_t * h2s_cons;
		h2s_cons                = CONTAINEROF(pgr->ring, mlc_h2s_cons_t, ring);
		h2s_cons->stats.xfers++;
	})

	return consumed;

} // mlc_h2s_process_cb

static uint32
mlc_h2s_process(mlc_h2s_t * h2s, uint intstatus)
{
	uint32          h2s_regs_idx;
	uint32          reschedule = 0;
	mlc_h2s_cons_t* h2s_cons;
	mlc_dev_t     * dev             = h2s->dev;

	ASSERT(intstatus & MLC_TOP_H2S_INTMASK_WR_MASK);
	ASSERT((intstatus & ~MLC_TOP_H2S_INTMASK_WR_MASK) == 0);

	MLC_TRACE((MLC_FMT "mlc_h2s_dpc dev::h2s_intstatus isr[0x%08x]\n",
		MLC_H2S_VAL, intstatus));

	// Iterate and process each pending WR index update pending interrupt
	for (h2s_regs_idx = 0; h2s_regs_idx < MLC_H2S_REGS_MAX; ++h2s_regs_idx)
	{
		uint32 h2s_regs_bitmap  = (1 << h2s_regs_idx); // bit index to bitmap
		if (intstatus & h2s_regs_bitmap)
		{
			uint32 mlc_unit     = MLC_H2S_REGS_PEER(h2s_regs_idx) + dev->mlo_unit;
			uint32 svc_idx	    = MLC_H2S_REGS_SVC_IDX(h2s_regs_idx);
			uint32 budget	    = h2s->svc[svc_idx].budget;
			h2s_cons	    = h2s->cons[mlc_unit][svc_idx];

			MLC_TRACE((MLC_FMT "mlc_h2s_dpc mlc_unit[%d] svc_idx[%d]\n",
				MLC_H2S_VAL, mlc_unit, svc_idx));

			if (mlc_local_consume(dev, &h2s_cons->pgr, budget,
				mlc_h2s_process_cb, h2s)) {
				reschedule |= h2s_regs_bitmap;
			}

			intstatus &= ~h2s_regs_bitmap; // clear bit in bitmap
		}

		if (intstatus == 0U) break;
	}

	/* Reschedule if needed */
	return reschedule;
} // mlc_h2s_process

/**
 * ISR for processing top level MLC H2S interface update interrupt (MLC_INTSTATUS.H2S_INT).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */

static bool
mlc_isr_h2s_top(uint32 intstatus, void *cbdata)
{
	mlc_h2s_t *h2s  = (mlc_h2s_t*)cbdata;
	mlc_dev_t *dev  = h2s->dev;

	ASSERT(intstatus & MLC_TOP_SYS_INTMASK_H2S_MASK);

	/* Read H2S interrupt status and call any registered handlers */
	mlc_intr_process(dev->osh, MLC_INTR_H2S);

	/* Don't request handler function */
	return FALSE;
}

/**
 * Interrupt handler for processing top level MLC H2S write index update interrupts
 * (H2S_INTSTATUS.*).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mlc_handler_h2s(uint32 intstatus, void *cbdata)
{
	mlc_h2s_t * h2s = (mlc_h2s_t *)cbdata;

	/* Process pending H2S indications, reschedule if needed */
	return mlc_h2s_process(h2s, intstatus);
}

void
mlc_h2s_cons_reconfig(mlc_h2s_t * h2s, uint8 new_mlo_unit)
{
	mlc_dev_t * dev = h2s->dev;

	wlc_sts_xfer_mlc_h2s_cons_reconfig(dev->wlc, new_mlo_unit);
}
