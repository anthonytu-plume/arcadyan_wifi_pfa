/*
 * +--------------------------------------------------------------------------+
 * MLC SW to SW messaging over PCIe with Pager at destination.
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
 * $Id: mlc_s2s.c 879434 2026-09-23 01:42:26Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * +--------------------------------------------------------------------------+
 */
#include <typedefs.h>
#include <osl.h>
#include <siutils.h>
#include <hndsoc.h>
#include <bcmutils.h>
#include <hndbme.h>
#include <bcmhme.h>
#include <mlc_defs.h>
#include <mlc_lib.h>

/*
 * +--------------------------------------------------------------------------+
 * S2S apix Notation:
 *      6 sets of mlc_s2s_regs_t are arranged in a two dimensional array,
 *      indexed by apix and s2s_prio.
 *
 * On MAP, apix is essentially the (peer's mlc_unit - 1).
 * On AAP, only the first two mlc_s2s_regs_t are needed, i. apix is 0 to
 *         represent the MAP as the peer.
 * +--------------------------------------------------------------------------+
 */

static uint32 mlc_handler_s2s_top(uint32 intstatus, void *cbdata);

#if defined(MLC_REBIND)
static void mlc_s2s_reset(mlc_s2s_t * s2s, uint8 apix, enum mlc_s2s_prio_e s2s_prio);
#endif /* MLC_REBIND */

#define WL_SYS_STATE_BYTES 1024
#define WL_SYS_STATE_WORDS (WL_SYS_STATE_BYTES / 4)
typedef struct wl_sys // Mimic some wlan protocol stack object, with some state
{
	union {
		uint8	       u8[WL_SYS_STATE_BYTES];
		uint32        u32[WL_SYS_STATE_WORDS];
	} state;
	struct wl_sys   * self;
	uint32            svc_idx;
	mlc_dev_t       * dev;
	mlc_s2s_t       * s2s;
	uint32            rx_cnt;
	uint32            tx_cnt;
} wl_sys_t;

/*
 * +--------------------------------------------------------------------------+
 *  S2S device driver debug routines
 * +--------------------------------------------------------------------------+
 */

// Debug printing of enums
static const char * __mlc_s2s_svc_name[MLC_S2S_SVC_MAX + 1] =
	{ "SYS", "SCB", "PKT", "GEN", "HWA", "UNK" };

static const char *
_mlc_s2s_svc_name(const uint32 svc_idx)
{
	return (svc_idx < MLC_S2S_SVC_MAX) ?
		__mlc_s2s_svc_name[svc_idx] : __mlc_s2s_svc_name[MLC_S2S_SVC_MAX];
} // _mlc_s2s_svc_name

static const char * __mlc_s2s_prio_name[MLC_S2S_PRIO_MAX + 1] =
	{ "LO", "HI", "??" };

static const char *
_mlc_s2s_prio_name(const enum mlc_s2s_prio_e s2s_prio)
{
	return (s2s_prio < MLC_S2S_PRIO_MAX) ?
		__mlc_s2s_prio_name[s2s_prio] : __mlc_s2s_prio_name[MLC_S2S_PRIO_MAX];
} // _mlc_s2s_prio_name

static const char * __mlc_s2s_dir_name[MLC_S2S_DIR_MAX + 1] =
	{ "UNK", "M2A", "A2M", "INV" };

static const char *
_mlc_s2s_dir_name(const enum mlc_s2s_dir_e s2s_dir)
{
	return (s2s_dir < MLC_S2S_DIR_MAX) ?
		__mlc_s2s_dir_name[s2s_dir] : __mlc_s2s_dir_name[MLC_S2S_DIR_MAX];
} // _mlc_s2s_dir_name

static const char * __mlc_s2s_role_name[MLC_S2S_ROLE_MAX + 1] =
	{ "UNKN", "CONS", "PROD", "INVD" };

static const char *
_mlc_s2s_role_name(const enum mlc_s2_role_e s2s_role)
{
	return (s2s_role < MLC_S2S_ROLE_MAX) ?
		__mlc_s2s_role_name[s2s_role] : __mlc_s2s_role_name[MLC_S2S_ROLE_MAX];
} // _mlc_s2s_role_name

uintptr __mlc_s2s_static(void);
uintptr // avoid compiler warns of static: may be used in dumps, error, trace
__mlc_s2s_static(void)
{
	return (uintptr)_mlc_s2s_svc_name(MLC_S2S_SVC_MAX)
	     + (uintptr)_mlc_s2s_prio_name(MLC_S2S_PRIO_MAX)
	     + (uintptr)_mlc_s2s_dir_name(0)
	     + (uintptr)_mlc_s2s_role_name(MLC_S2S_ROLE_MAX);
} // __mlc_s2s_static

#if defined(MLC_DUMP_BUILD)
static void // Dump a mlc_s2s_svc_t
BCMPAGEABLEFN(_mlc_s2s_svc_dump)(mlc_s2s_svc_t * s2s_svc, struct bcmstrbuf * b)
{
	if (s2s_svc == NULL) return;
	MLC_BPRINT(b, "    %u %s " MLC_CB_FMT " seq_num prod %u cons %u\n",
		s2s_svc->svc_idx, _mlc_s2s_svc_name(s2s_svc->svc_idx),
		(uintptr)s2s_svc->cbfunc, s2s_svc->cbdata,
		s2s_svc->prod_seq_num, s2s_svc->cons_seq_num);

	MLC_STATS_EXPR(MLC_BPRINT(b, "           :STATS: bytes %u xfers %u\n",
		s2s_svc->stats.bytes, s2s_svc->stats.xfers));
	MLC_STATS_ZERO(s2s_svc->stats.bytes);
	MLC_STATS_ZERO(s2s_svc->stats.xfers);
} // _mlc_s2s_svc_dump

static void // Dump a mlc_s2s_ipc_t
BCMPAGEABLEFN(_mlc_s2s_ipc_dump)(mlc_s2s_ipc_t * s2s_ipc, struct bcmstrbuf * b)
{
	if (s2s_ipc == NULL) return;
	MLC_BPRINT(b, "  S2SIPC %s_%s_%u_%s s2s_regs %p" HADDR64_FMT "\n",
		_mlc_s2s_role_name(s2s_ipc->role),
		_mlc_s2s_dir_name(s2s_ipc->dir),
		s2s_ipc->peer_unit, _mlc_s2s_prio_name(s2s_ipc->prio),
		s2s_ipc->s2s_regs, HADDR_U64_VAL(s2s_ipc->ring.haddr_u64));
	mlc_ring_dump(&s2s_ipc->ring, b);
	MLC_STATS_EXPR(MLC_BPRINT(b,
		"           :STATS: bytes %u xfers %u fails %u\n",
		s2s_ipc->stats.bytes, s2s_ipc->stats.xfers, s2s_ipc->stats.fails));
	MLC_STATS_ZERO(s2s_ipc->stats.bytes);
	MLC_STATS_ZERO(s2s_ipc->stats.xfers);
	MLC_STATS_ZERO(s2s_ipc->stats.fails);
} // _mlc_s2s_ipc_dump

void // Dump the driver state and S2S block registers
BCMPAGEABLEFN(mlc_s2s_dump)(mlc_s2s_t * s2s, struct bcmstrbuf * b,
             bool verbose, bool regs_dump, uint32 s2s_bitmap)
{
#ifdef DONGLEBUILD
	uint32			apix;
#endif /* DONGLEBUILD */
	enum mlc_s2s_svc_e	svc_idx;
	enum mlc_s2s_prio_e	prio;
	uint32			mlc_unit;
	mlc_dev_t		*dev = MLC_DEV(s2s); // audits s2s pointer

	MLC_BPRINT(b, MLC_FMT
		"enab_bitmap 0x%04x\n"
		"      SVC  budgets [%d %d] rings prod %p cons %p\n",
		MLC_VAL(dev, MLC_S2S), s2s->enab_bitmap,
		s2s->budget[MLC_S2S_PRIO_LO], s2s->budget[MLC_S2S_PRIO_HI],
		s2s->prod_ipc, s2s->cons_ipc);

	for (svc_idx = 0; svc_idx < MLC_S2S_SVC_MAX; ++svc_idx) {
		_mlc_s2s_svc_dump(&s2s->svc[svc_idx], b);
	}

	for (mlc_unit = 0; mlc_unit < dev->max_unit; ++mlc_unit)
	{
		for (prio = 0; prio < MLC_S2S_PRIO_MAX; ++prio)
		{
			_mlc_s2s_ipc_dump(s2s->prod_ipc[mlc_unit][prio], b);
			_mlc_s2s_ipc_dump(s2s->cons_ipc[mlc_unit][prio], b);
			if (s2s->cons_mem[mlc_unit][prio]) {
				MLC_BPRINT(b, "           cons_mem %p\n",
					s2s->cons_mem[mlc_unit][prio]);
			}
		}
	} // iterate producer and consumer ipc[MLC_UNIT_MAX][MLC_S2S_PRIO_MAX]

#ifdef DONGLEBUILD
	for (apix = 0; apix < (dev->max_unit - 1); ++apix)
	{
		for (prio = 0; prio < MLC_S2S_PRIO_MAX; ++prio)
		{
			mlc_pgr_t * pgr = &s2s->pgr[apix][prio];
			if (pgr->ring != NULL) mlc_pgr_dump(pgr, b);
		}
	}
#endif /* DONGLEBUILD */

#if defined(MLC_REGS_DUMP_BUILD)
	if (regs_dump) mlc_s2s_regs_dump(s2s, b, s2s_bitmap);
#endif
	MLC_BPRINT(b, "\n");
} // mlc_s2s_dump
#endif /* MLC_DUMP_BUILD */

#if defined(MLC_REGS_DUMP_BUILD)

#ifdef DONGLEBUILD
#define MLC_BPR_REG_S2S_PGR(b, _pgr_) \
	MLC_BPR_REG(b, _pgr_, mem_base_l); \
	MLC_BPR_REG(b, _pgr_, cfg); \
	MLC_BPR_REG(b, _pgr_, slot_ctrl[0]); \
	MLC_BPR_REG(b, _pgr_, slot_ctrl[1]); \
	MLC_BPR_REG(b, _pgr_, slot_status[0]); \
	MLC_BPR_REG(b, _pgr_, slot_status[1]);
#endif /* DONGLEBUILD */

void // Dump the S2S block registers
BCMPAGEABLEFN(mlc_s2s_regs_dump)(mlc_s2s_t * s2s, struct bcmstrbuf * b, uint32 s2s_bitmap)
{
	uint32          mlc_unit, mlc_unit_max; // iterator and loop control

	mlc_dev_t     * dev     = MLC_DEV(s2s); // audits s2s pointer
	mlc_regs_t    * regs    = dev->regs;

	// MAP's bitmap
	const uint32 mlc_s2s_map = MLC_S2S_BITMAP(MLC_UNIT_MAP, MLC_S2S_PRIO_LO)
	                         | MLC_S2S_BITMAP(MLC_UNIT_MAP, MLC_S2S_PRIO_HI);
	MLC_BPRINT(b,
		MLC_FMT "s2s_regs %p size %u offset 0x%04x s2s_bitmap 0x%04x\n",
		MLC_VAL(dev, MLC_S2S), regs->s2s, (uint32)sizeof(regs->s2s),
		(uint32)OFFSETOF(mlc_regs_t, s2s), (uint16)s2s_bitmap);

	// Fixup the s2s_bitmap, since the registers are not indexed by AP's ID
	if (s2s_bitmap == MLC_REG_ALL) {
		s2s_bitmap &= ~mlc_s2s_map; // clear MAP's bitmap
	}
	// Dump only A2M priorities, since MAP is included in requested bitmap
	mlc_unit_max = (s2s_bitmap & mlc_s2s_map) ? 1 : dev->max_unit;

	for (mlc_unit = 0; mlc_unit < mlc_unit_max; ++mlc_unit)
	{
		uint32  apix, i;
		for (i = 0; i < MLC_S2S_PRIO_MAX; ++i)
		{
			if ((s2s_bitmap & MLC_S2S_BITMAP(mlc_unit, i)) == 0U)
				continue;
			// yuck mlc_unit fixup
			apix = (mlc_unit == 0) ? mlc_unit : mlc_unit - 1;

			MLC_BPRINT(b,
				"  [%u][%u] [%p] size %u offset 0x%04x s2s_bitmap 0x%04x\n",
				apix, i, &regs->s2s[apix][i], (uint32)sizeof(mlc_s2s_regs_t),
				(uint32)OFFSETOF(mlc_regs_t, s2s[apix][i]),
				MLC_S2S_BITMAP(mlc_unit, i));

			MLC_BPR_REG(b, s2s[apix][i], cfg);
			MLC_BPR_REG(b, s2s[apix][i], ctl);
			MLC_BPR_REG(b, s2s[apix][i], sts);
			MLC_BPR_REG(b, s2s[apix][i], debug);
			MLC_BPR_REG(b, s2s[apix][i], sa_base_lo);
			MLC_BPR_REG(b, s2s[apix][i], sa_base_hi);
			MLC_BPR_REG(b, s2s[apix][i], size);
			MLC_BPR_REG(b, s2s[apix][i], cons_wridx);
			MLC_BPR_REG(b, s2s[apix][i], cons_rdidx);
			MLC_BPR_REG(b, s2s[apix][i], dma_template);
#ifdef DONGLEBUILD
			// mem_base_l, cfg, slot_ctrl[], slot_status[], index_reg_[lo, hi]
			MLC_BPR_REG_S2S_PGR(b, s2s[apix][i].pgr);
#else
			MLC_BPR_REG(b, s2s[apix][i].pgr, cfg);
#endif /* DONGLEBUILD */
			MLC_BPR_REG(b, s2s[apix][i], peer_prod_rdidx_lo);
			MLC_BPR_REG(b, s2s[apix][i], peer_prod_rdidx_hi);
			MLC_BPR_REG(b, s2s[apix][i], prod_status);
			MLC_BPR_REG(b, s2s[apix][i], prod_wridx);
			MLC_BPR_REG(b, s2s[apix][i], prod_rdidx);
			MLC_BPR_REG(b, s2s[apix][i], peer_cons_wridx_lo);
			MLC_BPR_REG(b, s2s[apix][i], peer_cons_wridx_hi);
		}
	}
} // mlc_s2s_regs_dump
#endif /* MLC_REGS_DUMP_BUILD */

/*
 * +--------------------------------------------------------------------------+
 *  S2S device driver helper routines
 * +--------------------------------------------------------------------------+
 */

static void // Default drop handler bound to all services
_mlc_s2s_svc_drop(uint32 svc_idx, void * svc_cbdata, mlc_s2s_msg_t * msg,
	S2S_CONSUME_E *consumed)
{
	mlc_s2s_t * s2s = (mlc_s2s_t*)svc_cbdata;

	BCM_REFERENCE(s2s);
	MLC_ERROR((MLC_FMT "ERROR: dropping" MLC_S2S_MSG_RTG_FMT " SVC_%s\n",
		MLC_S2S_VAL, MLC_S2S_MSG_VAL(msg), _mlc_s2s_svc_name(svc_idx)));
	MLC_STATS_EXPR(MLC_ERROR(("  ERROR bytes %u xfers %u\n",
		s2s->svc[svc_idx].stats.bytes, s2s->svc[svc_idx].stats.xfers)));
} // _mlc_s2s_svc_drop

/*
 * +--------------------------------------------------------------------------+
 *  S2S device driver bringup routines
 * +--------------------------------------------------------------------------+
 */

int // Register a WLAN callback handler with S2S to deliver consumed messages
mlc_s2s_svc_config(mlc_dev_t *dev, enum mlc_s2s_svc_e svc_idx,
                   mlc_s2s_svc_cb_t svc_cbfunc, void *svc_cbdata)
{
	mlc_s2s_t * s2s;

	MLC_AUDIT_DEV(dev);
	s2s = &dev->s2s;

	MLC_TRACE((MLC_FMT "Register %u. SVC_%s" MLC_CB_FMT "\n", MLC_S2S_VAL,
		svc_idx, _mlc_s2s_svc_name(svc_idx), (uintptr)svc_cbfunc, svc_cbdata));
	if (svc_idx >= MLC_S2S_SVC_MAX) {
		MLC_ERROR(("  Bad svc_idx %u failure\n", svc_idx));
		return BCME_BADARG;
	}

	s2s->svc[svc_idx].svc_idx       = svc_idx;
	s2s->svc[svc_idx].prod_seq_num  = 0;
	s2s->svc[svc_idx].cons_seq_num  = 0;
	s2s->svc[svc_idx].cbfunc        = svc_cbfunc;
	s2s->svc[svc_idx].cbdata        = svc_cbdata;
	MLC_STATS_ZERO(s2s->svc[svc_idx].stats.bytes);
	MLC_STATS_ZERO(s2s->svc[svc_idx].stats.xfers);

	return BCME_OK;
} // mlc_s2s_svc_config

int // Attach a S2S device driver for the MLC Core's S2S sub block
BCMATTACHFN(mlc_s2s_attach)(mlc_dev_t * dev, mlc_s2s_t * s2s)
{
	enum mlc_s2s_svc_e svc_idx;
	int bcme = BCME_OK;

	MLC_ASSERT(dev == MLC_DEV(s2s));
	s2s->dev		= dev;
	MLC_TRACE((MLC_FMT "ATTACH BGN\n", MLC_S2S_VAL));
	for (svc_idx  = 0; svc_idx < MLC_S2S_SVC_MAX; ++svc_idx) {
		bcme += mlc_s2s_svc_config(dev, svc_idx, _mlc_s2s_svc_drop, s2s);
	}
	s2s->budget[MLC_S2S_PRIO_LO] = MLC_S2S_BUDGET_LO;
	s2s->budget[MLC_S2S_PRIO_HI] = MLC_S2S_BUDGET_HI;

	s2s->wl_sys = MALLOCZ(dev->osh, sizeof(wl_sys_t) * MLC_S2S_SVC_MAX);

	if (!s2s->wl_sys)
	{
		MLC_ERROR(("MLC: WL_SYS ALLOC FAILURE\n"));
		bcme = BCME_NOMEM;
		goto done;
	}

	/* Register handler for top level MLC S2S consumer write index update interrupts
	 * (@see mlc_handler_s2s_top).
	 */
	mlc_intr_register_and_enable(dev->osh, MLC_INTR_SYS,
		MLC_TOP_SYS_INTMASK_S2S_WR_MASK, NULL, NULL, mlc_handler_s2s_top, s2s);

	/* No need to process S2S mailbox interrupts in autonomous (HW) mode */

done:
	MLC_TRACE((MLC_FMT "ATTACH END %s\n", MLC_S2S_VAL, bcme ? "KO" : "OK"));

	return bcme;
} // mlc_s2s_attach

void
mlc_s2s_unbind_mlo_ipc(mlc_s2s_t * s2s)
{
	mlc_dev_t      * dev		    = s2s->dev;
	uint8            self_unit          = dev->mlo_unit;
	mlo_ipc_ap_t   * mlo_ipc_ap_self    = dev->mlo_ipc_ap_self;
	bool		 IS_MAP		    = FALSE;
	mlo_ipc_t      * mlo_ipc	    = dev->mlo_ipc;
	uint32           ipc_mem_size;
	enum mlc_s2s_prio_e s2s_prio;
	uint32           mlc_unit, mlc_unit_max;
#if defined(MLC_REBIND)
	uint8            apix;
	uint32           v32;

	BCM_REFERENCE(v32);
#endif /* MLC_REBIND */

	mlc_intr_disable(dev->osh, MLC_INTR_SYS, MLC_TOP_SYS_INTMASK_S2S_WR_MASK);

	dev->s2s.enab_bitmap = 0;

	if (self_unit == MLC_UNIT_MAP) {
		IS_MAP          = TRUE;
		mlc_unit_max    = mlo_ipc->sys.mlo_total;
	} else {
		IS_MAP          = FALSE;
		mlc_unit_max    = 1;
	}

	for (mlc_unit = 0; mlc_unit < mlc_unit_max; ++mlc_unit)
	{
		const uint16 s2s_msgsz[MLC_S2S_PRIO_MAX]
				    = {MLC_S2S_MSGSZ_LO, MLC_S2S_MSGSZ_HI};
		const uint16 s2s_depth[MLC_S2S_PRIO_MAX]
				    = {MLC_S2S_DEPTH_LO, MLC_S2S_DEPTH_HI};

		if (mlc_unit == self_unit) continue;

		for (s2s_prio = 0; s2s_prio < MLC_S2S_PRIO_MAX; ++s2s_prio) {
			uint32 cons_mem_size = s2s_msgsz[s2s_prio] * 2;

			if (!s2s->cons_mem[mlc_unit][s2s_prio]) {
				continue;
			}
#if defined(MLC_REBIND)
			if (IS_MAP) {
				apix = mlc_unit - 1; // used in local MAP's regs
			} else {
				apix = 0;             // used in local AAP's regs
			}
			v32 = MLC_RD_REG_NAME(MLC_S2S, dev->regs, s2s[apix][s2s_prio], cfg);
			if (BCM_GBIT(v32, MLC_S2S_CFG_MODULEEN)) {
				mlc_s2s_reset(s2s, apix, s2s_prio);
			}
#endif /* MLC_REBIND */

			if (!IS_MAP) {
				uint32          ring_mem_size;
				uint16          elem_size, elems_max;

				elem_size       = s2s_msgsz[s2s_prio];
				elems_max       = s2s_depth[s2s_prio];
				ring_mem_size   = elem_size * elems_max;

				/* Allocate a2m and m2s rings. In FD mode this
				 * should be in host DDR
				 */
				MLC_IPC_RING_FREE(dev, mlo_ipc_ap_self->s2s_a2m[s2s_prio],
					s2s->buf_a2m[s2s_prio],	ring_mem_size);

				MLC_IPC_RING_FREE(dev, mlo_ipc_ap_self->s2s_m2a[s2s_prio],
					s2s->buf_m2a[s2s_prio],	ring_mem_size);
			}

			MFREE(dev->osh, s2s->cons_mem[mlc_unit][s2s_prio], cons_mem_size);
			s2s->cons_mem[mlc_unit][s2s_prio] = NULL;
			s2s->prod_ipc[mlc_unit][s2s_prio] = NULL;
			s2s->cons_ipc[mlc_unit][s2s_prio] = NULL;
			bzero(&s2s->pgr[apix][s2s_prio], sizeof(mlc_pgr_t));
		}
	}

	ipc_mem_size        = sizeof(mlc_s2s_ipc_t) * s2s->rings_tot;

	if (s2s->prod_ipc_mem) {
		MFREE(dev->osh, s2s->prod_ipc_mem, ipc_mem_size);
		s2s->prod_ipc_mem = NULL;
	}

	if (s2s->cons_ipc_mem) {
		MFREE(dev->osh, s2s->cons_ipc_mem, ipc_mem_size);
		s2s->cons_ipc_mem = NULL;
	}
}

int
BCMATTACHFN(mlc_s2s_detach)(mlc_s2s_t * s2s)
{
	mlc_dev_t      * dev		    = s2s->dev;

	mlc_s2s_unbind_mlo_ipc(s2s);

	if (s2s->wl_sys) {
		MFREE(dev->osh, s2s->wl_sys, (sizeof(wl_sys_t) * MLC_S2S_SVC_MAX));
		s2s->wl_sys = NULL;
	}

	return BCME_OK;
}

/*
 * +--------------------------------------------------------------------------+
 *  S2S device driver BIND self to MLO IPC
 * +--------------------------------------------------------------------------+
 */

int // Allocate resources and bind self to MLO IPC
BCMATTACHMLOFN(mlc_s2s_bind_mlo_ipc)(mlc_s2s_t * s2s, mlo_ipc_t * mlo_ipc)
{
	bool             IS_MAP;
	uint32           ipc_mem_size;
	uint32           mlc_unit, mlc_unit_max; // iterator, loop control
	enum mlc_s2s_prio_e s2s_prio;
	mlc_s2s_ipc_t  * prod_ipc;
	mlc_s2s_ipc_t  * cons_ipc;
	mlc_s2s_regs_t * s2s_regs;

	mlc_dev_t      * dev                = MLC_DEV(s2s);
	uint8            self_unit          = dev->mlo_unit;
	mlo_ipc_ap_t   * mlo_ipc_ap_self    = dev->mlo_ipc_ap_self;
	mlc_regs_t     * regs               = dev->regs;
	int              bcme               = BCME_OK;

	const uint16 s2s_msgsz[MLC_S2S_PRIO_MAX]
	                    = {MLC_S2S_MSGSZ_LO, MLC_S2S_MSGSZ_HI};
	const uint16 s2s_depth[MLC_S2S_PRIO_MAX]
	                    = {MLC_S2S_DEPTH_LO, MLC_S2S_DEPTH_HI};

	MLC_TRACE((MLC_FMT "BIND BGN\n", MLC_S2S_VAL));

#if defined(MLC_REBIND)
	if (dev->state != mlc_state_bind_e) {
		MLC_TRACE((MLC_FMT "BIND END rings_tot %u\n",
			MLC_S2S_VAL, s2s->rings_tot));
		return bcme;
	}
#endif /* MLC_REBIND */

	/*
	 * On MAP, need M2A[LO,HI] rings to all AAPs. So on MAP, loop over mlo_total
	 * excluding self unit. On AAP, need A2M[LO,HI] to only MAP. Since MAP's
	 * MLO unit is 0, loop to 1.
	 */
	if (self_unit == MLC_UNIT_MAP) {
		IS_MAP          = TRUE;
		mlc_unit_max    = mlo_ipc->sys.mlo_total;
		s2s->rings_tot  = PCIE_IPC_MLO_M2A_TOT(mlo_ipc->sys.mlo_total);
	} else {
		IS_MAP          = FALSE;
		mlc_unit_max    = 1;
		s2s->rings_tot  = PCIE_IPC_MLO_A2M_TOT;
	}

	MLC_TRACE((MLC_FMT "alloc mlc_s2s_ipc %u bytes x %u rings for prod,cons\n",
	           MLC_S2S_VAL, (uint32)sizeof(mlc_s2s_ipc_t), s2s->rings_tot));

#if defined(MLC_REBIND)
	if (dev->state == mlc_state_rebind_e) {
		MLC_ASSERT(s2s->prod_ipc_mem != NULL);
		MLC_ASSERT(s2s->cons_ipc_mem != NULL);
	} else
#endif /* MLC_REBIND */
	{
		ipc_mem_size    = sizeof(mlc_s2s_ipc_t) * s2s->rings_tot;

		s2s->prod_ipc_mem = MALLOCZ(dev->osh, ipc_mem_size);
		s2s->cons_ipc_mem = MALLOCZ(dev->osh, ipc_mem_size);

		if ((s2s->prod_ipc_mem == NULL) || (s2s->cons_ipc_mem == NULL))
		{
			MLC_ERROR((MLC_FMT "malloc size %u failure [%p %p]\n",
				MLC_S2S_VAL, ipc_mem_size, s2s->prod_ipc_mem, s2s->cons_ipc_mem));
			MLC_ASSERT(s2s->prod_ipc_mem != NULL);
			MLC_ASSERT(s2s->cons_ipc_mem != NULL);
			bcme = BCME_NOMEM;
			goto mlc_s2s_bind_mlo_ipc_fault;
		}
	}

	prod_ipc            = (mlc_s2s_ipc_t *)(s2s->prod_ipc_mem);
	cons_ipc            = (mlc_s2s_ipc_t *)(s2s->cons_ipc_mem);
	s2s_regs            = &regs->s2s[0][0];

	for (mlc_unit = 0; mlc_unit < mlc_unit_max; ++mlc_unit)
	{
		if (mlc_unit == self_unit) continue;

		for (s2s_prio = 0; s2s_prio < MLC_S2S_PRIO_MAX; ++s2s_prio)
		{
#if defined(MLC_REBIND)
			if (dev->state == mlc_state_rebind_e) {
				MLC_ASSERT(s2s->cons_mem[mlc_unit][s2s_prio] != NULL);
			} else
#endif /* MLC_REBIND */
			{
				uint32 cons_mem_size = s2s_msgsz[s2s_prio] * 2;

				s2s->cons_mem[mlc_unit][s2s_prio] =
					MALLOCZ(dev->osh, cons_mem_size);

				if (s2s->cons_mem[mlc_unit][s2s_prio] == NULL)
				{
					MLC_ERROR((MLC_FMT "%u::%u alloc %u failure\n",
						MLC_S2S_VAL, mlc_unit, s2s_prio, cons_mem_size));
					MLC_ASSERT(s2s->cons_mem[mlc_unit][s2s_prio] != NULL);
					bcme = BCME_NOMEM;
					goto mlc_s2s_bind_mlo_ipc_fault;
				}
			}

			prod_ipc->prio      = s2s_prio;
			cons_ipc->prio      = s2s_prio;

			prod_ipc->role      = MLC_S2S_ROLE_PROD;
			cons_ipc->role      = MLC_S2S_ROLE_CONS;

			prod_ipc->peer_unit = mlc_unit;
			cons_ipc->peer_unit = mlc_unit;

			prod_ipc->s2s_regs  = s2s_regs;
			cons_ipc->s2s_regs  = s2s_regs;

			if (IS_MAP) {
				prod_ipc->dir   = MLC_S2S_DIR_M2A;
				cons_ipc->dir   = MLC_S2S_DIR_A2M;
			} else {
				prod_ipc->dir   = MLC_S2S_DIR_A2M;
				cons_ipc->dir   = MLC_S2S_DIR_M2A;
			}
			// MLC_STATS_ZERO prod_pc, cons_ipc stats: bytes, xfers, fails

			// AAP allocates BHM for both A2M prod and M2A cons
			if (!IS_MAP && (dev->state != mlc_state_rebind_e))
			{
				uint32          ring_mem_size;
				uint16          elem_size, elems_max;

				/* Using HME default align requirements.
				 * MLO IPC doesn't use S2P private window
				 * so no need of any boundary limits
				 */
				uint32 align_bits = PCIE_IPC_HME_ALIGN_BITS;
				uint32 bound_bits = 0;

				elem_size       = s2s_msgsz[s2s_prio];
				elems_max       = s2s_depth[s2s_prio];
				ring_mem_size   = elem_size * elems_max;

				/* Allocate a2m and m2s rings. In FD mode this
				 * should be in host DDR
				 */
				MLC_IPC_RING_ALLOC(dev, mlo_ipc_ap_self->s2s_a2m[s2s_prio],
					s2s->buf_a2m[s2s_prio],
					ring_mem_size, align_bits,
					bound_bits, MLC_S2S, elem_size, elems_max);

				MLC_IPC_RING_ALLOC(dev, mlo_ipc_ap_self->s2s_m2a[s2s_prio],
					s2s->buf_m2a[s2s_prio],
					ring_mem_size, align_bits,
					bound_bits, MLC_S2S, elem_size, elems_max);
			}

			s2s->prod_ipc[mlc_unit][s2s_prio]               = prod_ipc;
			s2s->cons_ipc[mlc_unit][s2s_prio]               = cons_ipc;

			prod_ipc++; cons_ipc++; s2s_regs++; // advance iterator

		} // iterate MLC_S2S_PRIO_MAX

	} // iterate mlc_unit_max(MAP::mlo_total | AAP::1)

	// Update the s2s_rings_tot
	mlo_ipc_ap_self->s2s_rings_tot  = s2s->rings_tot;

	MLC_TRACE((MLC_FMT "BIND END rings_tot %u\n",
		MLC_S2S_VAL, s2s->rings_tot));
	return bcme;

mlc_s2s_bind_mlo_ipc_fault:

	for (mlc_unit = 0; mlc_unit < mlc_unit_max; ++mlc_unit)
	{
		for (s2s_prio = 0; s2s_prio < MLC_S2S_PRIO_MAX; ++s2s_prio)
		{
			if (s2s->cons_mem[mlc_unit][s2s_prio]) {
				uint32 cons_mem_size     = s2s_msgsz[s2s_prio] * 2;
				MFREE(dev->osh, s2s->cons_mem[mlc_unit][s2s_prio], cons_mem_size);
				s2s->cons_mem[mlc_unit][s2s_prio] = NULL;
			}
		}
	}
	ipc_mem_size           = sizeof(mlc_s2s_ipc_t) * s2s->rings_tot;
	if (s2s->prod_ipc_mem != NULL) {
		MFREE(dev->osh, s2s->prod_ipc_mem, ipc_mem_size);
		s2s->prod_ipc_mem  = NULL;
	}
	if (s2s->cons_ipc_mem != NULL) {
		MFREE(dev->osh, s2s->cons_ipc_mem, ipc_mem_size);
		s2s->cons_ipc_mem  = NULL;
	}

	MLC_TRACE((MLC_FMT "BIND FAULT %d\n", MLC_S2S_VAL, bcme));
	return bcme;

} // mlc_s2s_bind_mlo_ipc

#if defined(MLC_REBIND)
static void
mlc_s2s_reset(mlc_s2s_t * s2s, uint8 apix, enum mlc_s2s_prio_e s2s_prio)
{
	mlc_dev_t     * dev             = MLC_DEV(s2s);
	mlc_regs_t    * regs            = dev->regs;
	uint32          v32;
	int             poll_loop;

	/* MLC_S2S_CFG: set suspend[16] */
	v32 = MLC_RD_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], cfg);
	v32 |= BCM_SBIT(MLC_S2S_CFG_SUSPEND);
	MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], cfg, v32);

	/* MLC_S2S_STS: polling pageinstate[15:12] until 0 */
	poll_loop = 10000;
	v32 = MLC_RD_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], sts);
	while ((BCM_GBF(v32, MLC_S2S_STS_PAGEINSTATE) != 0) &&
		(poll_loop-- > 0)) {
		OSL_DELAY(1);
		v32 = MLC_RD_REG_NAME(MLC_S2S, regs,
			s2s[apix][s2s_prio], sts);
	};
	MLC_ASSERT(BCM_GBF(v32, MLC_S2S_STS_PAGEINSTATE) == 0);

	/* MLC_S2S_CFG: clear suspend[16] */
	v32 = MLC_RD_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], cfg);
	v32 = BCM_CBIT(v32, MLC_S2S_CFG_SUSPEND);
	MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], cfg, v32);
	MLC_RD_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], cfg);
	OSL_DELAY(1);

	/* MLC_S2S_CFG: clear moduleEn[0] */
	v32 = BCM_CBIT(v32, MLC_S2S_CFG_MODULEEN);
	MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], cfg, v32);
	MLC_RD_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], cfg);
	OSL_DELAY(1);

	/* Confirm all rd/wr indices are reset to 0 by HW */
	v32 = MLC_RD_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], cons_wridx);
	if (v32 != 0) {
		MLC_PRINT("wl%d: %s: [%u][%u] cons_wridx 0x%08x\n",
			dev->ap_unit, __FUNCTION__, apix, s2s_prio, v32);
		goto reset_fault;
	}

	v32 = MLC_RD_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], cons_rdidx);
	if (v32 != 0) {
		MLC_PRINT("wl%d: %s: [%u][%u] cons_rdidx 0x%08x\n",
			dev->ap_unit, __FUNCTION__, apix, s2s_prio, v32);
		goto reset_fault;
	}

	v32 = MLC_RD_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], prod_wridx);
	if (v32 != 0) {
		MLC_PRINT("wl%d: %s: [%u][%u] prod_wridx 0x%08x\n",
			dev->ap_unit, __FUNCTION__, apix, s2s_prio, v32);
		goto reset_fault;
	}

	v32 = MLC_RD_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], prod_rdidx);
	if (v32 != 0) {
		MLC_PRINT("wl%d: %s: [%u][%u] prod_rdidx 0x%08x\n",
			dev->ap_unit, __FUNCTION__, apix, s2s_prio, v32);
		goto reset_fault;
	}

	return;

reset_fault:
#if defined(MLC_REGS_DUMP_BUILD)
	mlc_s2s_regs_dump(s2s, NULL, MLC_REG_ALL);
#endif /* MLC_REGS_DUMP_BUILD */
	MLC_ASSERT(0);
}
#endif /* MLC_REBIND */

/*
 * +--------------------------------------------------------------------------+
 *  S2S device driver LINK to peer's MLO IPC
 * +--------------------------------------------------------------------------+
 */

int // Link to peer AP's MLO IPC
BCMATTACHMLOFN(mlc_s2s_link_mlo_ipc)(mlc_s2s_t * s2s, mlo_ipc_t * mlo_ipc)
{
	bool            IS_MAP;
	uint8           mlc_unit, mlc_unit_max;
	uint32          v32, defintmask;
	uint32          addr_lo, addr_hi;

	mlc_dev_t     * dev             = MLC_DEV(s2s);
	uint8           self_unit       = dev->mlo_unit;
	mlo_ipc_ap_t  * mlo_ipc_ap_self = dev->mlo_ipc_ap_self;
	mlc_regs_t    * regs            = dev->regs;
	uint32          s2s_regs_bitmap = 0;
	int             bcme            = BCME_OK;
	uint64		ring_haddr_u64;

	const uint16 s2s_msgsz[MLC_S2S_PRIO_MAX]
	                    = {MLC_S2S_MSGSZ_LO, MLC_S2S_MSGSZ_HI};
	const uint16 s2s_depth[MLC_S2S_PRIO_MAX]
	                    = {MLC_S2S_DEPTH_LO, MLC_S2S_DEPTH_HI};

	MLC_TRACE((MLC_FMT "LINK BGN\n", MLC_S2S_VAL));

	ASSERT(dev->mlo_unit != MLC_UNIT_INV);

	IS_MAP              = (self_unit == MLC_UNIT_MAP) ? TRUE : FALSE;
	mlc_unit_max        = (self_unit == MLC_UNIT_MAP)
	                    ? mlo_ipc->sys.mlo_total : 1;

	for (mlc_unit = 0; mlc_unit < mlc_unit_max; ++mlc_unit)
	{
		enum mlc_s2s_prio_e s2s_prio;

		if (IS_MAP && !MLO_UNIT_IS_ACTIVE(dev, mlc_unit) &&
			!MLO_UNIT_IS_PEND_ACTIVE(dev, mlc_unit)) {
			continue;
		}

		for (s2s_prio = 0; s2s_prio < MLC_S2S_PRIO_MAX; ++s2s_prio)
		{
			uint32              apix;
			uint8               peer_unit;
			mlc_pgr_t         * pgr;
			mlc_s2s_regs_t    * s2s_regs;
			mlo_ipc_ap_t      * mlo_ipc_ap_peer;
			char                name[MLC_RING_NAME_SIZE];

			struct __peer_info {
				uint64		haddr_u64;
				uint64		haddr_va_u64;
				uint16          elem_size;
				uint16          elems_max;
				union {
					uintptr     cons_wridx; // Producer's peer cons_wridx
					uintptr     prod_rdidx; // Consumer's peer prod_rdidx
				}; // peer's wridx or rdidx register 32b address
				mlc_s2s_ipc_t * ipc;
			} prod, cons;

			prod.ipc            = s2s->prod_ipc[mlc_unit][s2s_prio];
			cons.ipc            = s2s->cons_ipc[mlc_unit][s2s_prio];

			if (prod.ipc == NULL) {
				MLC_ASSERT(cons.ipc == NULL);
				continue;
			}

			MLC_ASSERT(prod.ipc->peer_unit == cons.ipc->peer_unit);
			MLC_ASSERT(prod.ipc->s2s_regs  == cons.ipc->s2s_regs);

			peer_unit           = prod.ipc->peer_unit;
			mlo_ipc_ap_peer     = dev->mlo_ipc_ap_peer[peer_unit];
			s2s_regs            = prod.ipc->s2s_regs;

#if defined(MLC_REBIND)
			if ((dev->state == mlc_state_active_e) &&
				MLO_UNIT_IS_ACTIVE(dev, mlc_unit)) {
				if (IS_MAP) {
					apix = peer_unit - 1; // used in local MAP's regs
				} else {
					apix = 0;             // used in local AAP's regs
				}
				s2s->enab_bitmap |= MLC_S2S_BITMAP(mlc_unit, s2s_prio);
				s2s_regs_bitmap  |= MLC_S2S_REGS_BITMAP(apix, s2s_prio);
				continue;
			}
#endif /* MLC_REBIND */

			if (IS_MAP)
			{
				// Peer AAP always uses mlc_regs::s2s[0][s2s_prio]
				apix    = 0; // used to determine index_reg address on AAP

				// All circular rings are allocated by peer AAP BootHostMemory
				// So, fetch circular ring attributes from mlo_ipc_ap_peer
				MLC_ASSERT(prod.ipc->dir == MLC_S2S_DIR_M2A);
				HADDR64_TO_U64(mlo_ipc_ap_peer->s2s_m2a[s2s_prio].haddr64,
					prod.haddr_u64);
				HADDR64_TO_U64(mlo_ipc_ap_peer->s2s_m2a[s2s_prio].haddr64_va,
					prod.haddr_va_u64);
				prod.elem_size  = mlo_ipc_ap_peer->s2s_m2a[s2s_prio].elem_size;
				prod.elems_max  = mlo_ipc_ap_peer->s2s_m2a[s2s_prio].elems_max;
				// Producer's wridx needs to be transferred to consumer's wridx
				prod.cons_wridx = (uintptr)(mlo_ipc_ap_peer->mlc_apb_base +
					OFFSETOF(mlc_regs_t, s2s[apix][s2s_prio].cons_wridx));

				MLC_ASSERT(cons.ipc->dir == MLC_S2S_DIR_A2M);
				HADDR64_TO_U64(mlo_ipc_ap_peer->s2s_a2m[s2s_prio].haddr64,
					cons.haddr_u64);
				HADDR64_TO_U64(mlo_ipc_ap_peer->s2s_a2m[s2s_prio].haddr64_va,
					cons.haddr_va_u64);
				cons.elem_size  = mlo_ipc_ap_peer->s2s_a2m[s2s_prio].elem_size;
				cons.elems_max  = mlo_ipc_ap_peer->s2s_a2m[s2s_prio].elems_max;
				// Consumer's rdidx needs to be transferred to producer's rdidx
				cons.prod_rdidx = (uintptr)(mlo_ipc_ap_peer->mlc_apb_base +
					OFFSETOF(mlc_regs_t, s2s[apix][s2s_prio].prod_rdidx));

				apix    = peer_unit - 1; // used in configuring local MAP's regs
			}
			else // IS AAP
			{
				// On MAP, an AAP#n corresponds to mlc_regs::s2s[n-1][s2s_prio]
				apix    = self_unit - 1; // used to index_reg address on MAP

				MLC_ASSERT(prod.ipc->dir == MLC_S2S_DIR_A2M);
				HADDR64_TO_U64(mlo_ipc_ap_self->s2s_a2m[s2s_prio].haddr64,
					prod.haddr_u64);
				HADDR64_TO_U64(mlo_ipc_ap_self->s2s_a2m[s2s_prio].haddr64_va,
					prod.haddr_va_u64);
				prod.elem_size  = mlo_ipc_ap_self->s2s_a2m[s2s_prio].elem_size;
				prod.elems_max  = mlo_ipc_ap_self->s2s_a2m[s2s_prio].elems_max;
				// Producer's wridx needs to be transferred to consumer's wridx
				prod.cons_wridx = (uintptr)(mlo_ipc_ap_peer->mlc_apb_base +
					OFFSETOF(mlc_regs_t, s2s[apix][s2s_prio].cons_wridx));

				MLC_ASSERT(cons.ipc->dir == MLC_S2S_DIR_M2A);
				HADDR64_TO_U64(mlo_ipc_ap_self->s2s_m2a[s2s_prio].haddr64,
					cons.haddr_u64);
				HADDR64_TO_U64(mlo_ipc_ap_self->s2s_m2a[s2s_prio].haddr64_va,
					cons.haddr_va_u64);
				cons.elem_size  = mlo_ipc_ap_self->s2s_m2a[s2s_prio].elem_size;
				cons.elems_max  = mlo_ipc_ap_self->s2s_m2a[s2s_prio].elems_max;
				// Consumer's rdidx needs to be transferred to producer's rdidx
				cons.prod_rdidx = (uintptr)(mlo_ipc_ap_peer->mlc_apb_base +
					OFFSETOF(mlc_regs_t, s2s[apix][s2s_prio].prod_rdidx));

				apix    = 0; // used in configuring local AAP's regs
			}

#if defined(MLC_REBIND)
			/* Reset MLC S2S if S2S module was enabled */
			v32 = MLC_RD_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], cfg);
			if (BCM_GBIT(v32, MLC_S2S_CFG_MODULEEN)) {
				mlc_s2s_reset(s2s, apix, s2s_prio);
			}
#endif /* MLC_REBIND */

			snprintf(name, MLC_RING_NAME_SIZE - 1, "%s_%s_%u_%s",
				_mlc_s2s_role_name(prod.ipc->role),
				_mlc_s2s_dir_name(prod.ipc->dir), prod.ipc->peer_unit,
				_mlc_s2s_prio_name(prod.ipc->prio));
			name[MLC_RING_NAME_SIZE - 1] = '\0';

#if defined(DONGLEBUILD)
			ring_haddr_u64 = prod.haddr_u64;
#else /* ! DONGLEBUILD */
			ring_haddr_u64 = prod.haddr_va_u64;
#endif /* ! DONGLEBUILD */
			mlc_ring_init(&prod.ipc->ring, name,
				s2s_msgsz[s2s_prio], s2s_depth[s2s_prio],
				ring_haddr_u64, &s2s_regs->prod_wridx, &s2s_regs->prod_rdidx);

			snprintf(name, MLC_RING_NAME_SIZE - 1, "%s_%s_%u_%s",
				_mlc_s2s_role_name(cons.ipc->role),
				_mlc_s2s_dir_name(cons.ipc->dir), cons.ipc->peer_unit,
				_mlc_s2s_prio_name(cons.ipc->prio));
			name[MLC_RING_NAME_SIZE -1] = '\0';
#if defined(DONGLEBUILD)
			ring_haddr_u64 = cons.haddr_u64;
#else /* ! DONGLEBUILD */
			ring_haddr_u64 = cons.haddr_va_u64;
#endif /* ! DONGLEBUILD */
			mlc_ring_init(&cons.ipc->ring, name,
				s2s_msgsz[s2s_prio], s2s_depth[s2s_prio],
				ring_haddr_u64, &s2s_regs->cons_wridx, &s2s_regs->cons_rdidx);

			// --- Configure the PROD end of s2s_regs
			// prod_status      READ-ONLY
			// prod_wridx       updated by driver mlc_ring_t producer commit
			// prod_rdidx       updated by HW via consumer AP's peer_prod_rdidx
			v32 = prod.cons_wridx;

			// Compute the BAR address of prod.cons_wridx
			if (mlc_sbtopcie_translate(dev, peer_unit, v32,
				&addr_hi, &addr_lo, sizeof(uint32)) != BCME_OK) {
				MLC_ASSERT(0);
				return BCME_ERROR;
			}

			MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio],
			                peer_cons_wridx_lo, addr_lo);
			MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio],
			                peer_cons_wridx_hi, addr_hi);

			// --- Configure the CONS end of s2s_regs
			// sts              READ-ONLY
			// debug            READ-ONLY
			MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], sa_base_lo,
					U64_TO_LO32(cons.haddr_u64));
			v32 = U64_TO_HI32(cons.haddr_u64);
#if !defined(DONGLEBUILD)
			if (BUSTYPE(dev->sih->bustype) == SI_BUS) {
				/* do not translate */
			} else
#endif /* !defined(DONGLEBUILD) */
			{
				v32 = MLC_HOSTADDR64_HI32(v32);
			}
			MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], sa_base_hi, v32);
			v32 = cons.elems_max;
			MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], size, v32);
			// wridx            updated by peer MLC via peer_cons_wridx
			// rdidx            updated by mlc_ring_t on consumption by pgr

			v32 = (0U // dma_template: SA[NP:0 CO:0 AE:0] DA[NP:1 CO:1 PDWC:1]
				| BCM_SBIT(MLC_S2S_DMA_TEMPLATE_PIEDADESCTEMPLATENOTPCIE)
				| BCM_SBIT(MLC_S2S_DMA_TEMPLATE_PIEDADESCTEMPLATECOHERENT)
				| BCM_SBIT(MLC_S2S_DMA_TEMPLATE_PIEDADESCTEMPLATEPERDESCWC));
#if !defined(DONGLEBUILD)
			if (BUSTYPE(dev->sih->bustype) == SI_BUS) {
				v32 |= BCM_SBIT(MLC_S2S_DMA_TEMPLATE_PIESADESCTEMPLATENOTPCIE);
			}
#endif /* !defined(DONGLEBUILD) */
			MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], dma_template,
			                v32);

			// Setup the pager
			pgr                 = &s2s->pgr[apix][s2s_prio];
			pgr->ring           = &cons.ipc->ring;
			pgr->peer_unit      = cons.ipc->peer_unit;
			pgr->ring_id        = s2s_prio;
			pgr->op_mode        = (s2s_prio == MLC_S2S_PRIO_LO)
			                    ? mlc_pgr_op_mode_autonomous_e
			                    : mlc_pgr_op_mode_directed_e;
			pgr->wc_validation  = FALSE;
			pgr->op_role        = mlc_pgr_op_role_consumer_e;
			pgr->slot_iter      = 0U;

			MLC_ASSERT(s2s->cons_mem[mlc_unit][s2s_prio] != NULL);
#ifdef DONGLEBUILD /* Bypass pgr related register config for NIC mode */
			pgr->slot_ctrl[0]   = MLC_PGR_MSG_VACATE;
			pgr->slot_ctrl[1]   = MLC_PGR_MSG_VACATE;

			v32 = (uint32)((uintptr)(s2s->cons_mem[mlc_unit][s2s_prio]));
			MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], pgr.mem_base_l,
			                OSL_SLICE1_V2A(dev->osh, 0, v32));

			v32 = BCM_SBF(pgr->op_mode, MLC_S2S_PGR_CFG_OP_MODE)
				| BCM_SBF(pgr->op_role, MLC_S2S_PGR_CFG_OP_ROLE);
			MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], pgr.cfg, v32);

			MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio],
					pgr.slot_ctrl[0], pgr->slot_ctrl[0]);

			MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio],
					pgr.slot_ctrl[1], pgr->slot_ctrl[0]);

			pgr->regs           = &regs->s2s[apix][s2s_prio].pgr;
			pgr->slot_status[0] = MLC_PGR_IN_DMAXFER;
			pgr->slot_status[1] = MLC_PGR_IN_DMAXFER;
#else
			/* After 6718 rev9, SW needs to set AP_MODE to Consumer AP in NIC mode */
			v32 = BCM_SBF(mlc_pgr_op_role_consumer_e, MLC_S2S_PGR_CFG_OP_ROLE);
			MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], pgr.cfg, v32);
#endif /* DONGLEBUILD */

			pgr->slot_mem[0]    = s2s->cons_mem[mlc_unit][s2s_prio];
			pgr->slot_mem[1]    = (void*)((uintptr)pgr->slot_mem[0]
			                    + cons.ipc->ring.elem_size);

			// Setup the indirection registers to transfer indices
			v32 = cons.prod_rdidx;

			// Compute the BAR address of cons.prod_rdidx
			if (mlc_sbtopcie_translate(dev, peer_unit, v32,
				&addr_hi, &addr_lo, sizeof(uint32)) != BCME_OK) {
				MLC_ASSERT(0);
				return BCME_ERROR;
			}

			MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio],
			                peer_prod_rdidx_lo, addr_lo);
			MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio],
			                peer_prod_rdidx_hi, addr_hi);

			{   // elem_size split into 10 lo-bits in ctl and 3 hi-bits in cfg
				uint32 elem_size_lo10, elem_size_hi3;
				elem_size_lo10  =
					BCM_GBF(cons.elem_size, MLC_S2S_ELEM_SIZE_LO10);
				elem_size_hi3   =
					BCM_GBF(cons.elem_size, MLC_S2S_ELEM_SIZE_HI3);
				v32 = MLC_RD_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], ctl);
				v32 = BCM_CBF(v32, MLC_S2S_CTL_LAZYCOUNT);
				v32 |= BCM_SBF(1, MLC_S2S_CTL_LAZYCOUNT);
				v32 = BCM_CBF(v32, MLC_S2S_CTL_MACSTATUSSIZE);
				v32 |= BCM_SBF(elem_size_lo10, MLC_S2S_CTL_MACSTATUSSIZE);
				MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], ctl, v32);
				v32 = MLC_RD_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], cfg);
				v32 = BCM_CBF(v32, MLC_S2S_CFG_MACSTATUSSIZE_HI);
				v32 |= BCM_SBF(elem_size_hi3, MLC_S2S_CFG_MACSTATUSSIZE_HI)
				     | BCM_SBIT(MLC_S2S_CFG_MODULEEN); // S2S set#X ENABLED
				if (MLCREV_GE(dev->corerev, MLC_COREREV9)) {
					v32 |= BCM_SBIT(MLC_H2S_CFG_SEPARATE_WFC);
				}
				MLC_WR_REG_NAME(MLC_S2S, regs, s2s[apix][s2s_prio], cfg, v32);
			}

			s2s->enab_bitmap   |= MLC_S2S_BITMAP(mlc_unit, s2s_prio);

			// Map the s2s[apix][s2s_prio] into a bit position for use in INT
			s2s_regs_bitmap    |= MLC_S2S_REGS_BITMAP(apix, s2s_prio);

		} // iterate MLC_S2S_PRIO_MAX
	} // iterate mlc_unit_max(MAP::mlo_total | AAP::1)

	// S2S Consumer Write Index Update Interrupt
	// Mailbox Pager Interrupt is disabled as "synchronous" paging mode is used
	defintmask = BCM_SBF(s2s_regs_bitmap, MLC_TOP_SYS_INTMASK_S2S_WR)
	//		| BCM_SBF(s2s_regs_bitmap, MLC_TOP_SYS_INTMASK_S2S_MB)
			| 0U;
	if (defintmask) {
		mlc_intr_enable(dev->osh, MLC_INTR_SYS, defintmask);
	}

	MLC_TRACE((MLC_FMT "LINK END enab_bitmap 0x%04x defintmask 0x%08x\n",
		MLC_S2S_VAL, s2s->enab_bitmap, defintmask));

	return bcme;
} // mlc_s2s_link_mlo_ipc

/*
 * +--------------------------------------------------------------------------+
 *  S2S exported APIs for Producer and Consumer
 * +--------------------------------------------------------------------------+
 */

static void
BCMPAGEABLEFN(_mlc_s2s_msg_dump)(mlc_s2s_msg_t * msg, uint8 svc_idx, uint8 seq_num)
{
	//MLC_PRINT("  " MLC_S2S_MSG_RTG_FMT " %s seq_num %u\n",
	//	MLC_S2S_MSG_VAL(msg), _mlc_s2s_svc_name(svc_idx), seq_num);

	//prhex("S2S MSG Rx Data", msg->data, msg->bytes);
} // _mlc_s2s_msg_dump

int // Query space availability for transferring messages to a peer
mlc_s2s_prod_avail(mlc_dev_t *dev, uint8 mlo_unit, uint8 s2s_prio, bool force_get_rd)
{
	int                 prod_avail;
	mlc_s2s_ipc_t     * prod_ipc;

	mlc_s2s_t         * s2s     = &dev->s2s;

	MLC_AUDIT_DEV(dev);
	MLC_TRACE((MLC_FMT "prod_avail %s %s\n",
		MLC_S2S_VAL, mlc_ap_name(mlo_unit), _mlc_s2s_prio_name(s2s_prio)));
	prod_ipc = s2s->prod_ipc[mlo_unit][s2s_prio];

	if (prod_ipc == NULL) return BCME_ERROR;

	if (force_get_rd) {
		/* Force refresh/update the RD pointer */
		MLC_RING_PROD_GET_RD(&prod_ipc->ring);
	}
	prod_avail = MLC_RING_PROD_AVAIL(&prod_ipc->ring);
	if (!force_get_rd && prod_avail == 0) {
		MLC_RING_PROD_GET_RD(&prod_ipc->ring);
		prod_avail = MLC_RING_PROD_AVAIL(&prod_ipc->ring);
	}

	return prod_avail;

} // mlc_s2s_prod_avail

/**
 * Request the MLC S2S driver to initiate the delivery of the message to the peer.
 *
 * @param[in] svc_idx       S2S can service multiple parties, eg MLC_S2S_SVC_SPARE for the
 *                          'Station Assoc/Disassoc cubby'.
 */
int
mlc_s2s_msg_xfer(mlc_dev_t *dev, enum mlc_s2s_svc_e svc_idx, mlc_s2s_msg_t * msg)
{
	uint32              elem_idx;
	uint64              dst_u64, src_u64;
	mlc_s2s_ipc_t     * prod_ipc;
	mlc_s2s_svc_t     * s2s_svc;

	mlc_s2s_t         * s2s     = &dev->s2s;

	MLC_AUDIT_DEV(dev);
	MLC_ASSERT(msg != NULL);
	MLC_ASSERT(svc_idx < MLC_S2S_SVC_MAX);

	MLC_TRACE((MLC_FMT "msg_xfer %s %s %s len %d\n", MLC_S2S_VAL,
	           mlc_ap_name(msg->rtg.mlo_unit),
	           _mlc_s2s_prio_name(msg->rtg.s2s_prio),
	           _mlc_s2s_svc_name(svc_idx), msg->bytes));

	prod_ipc            = s2s->prod_ipc[msg->rtg.mlo_unit][msg->rtg.s2s_prio];
	if (prod_ipc == NULL) return BCME_ERROR;
	elem_idx            = MLC_RING_PROD(&prod_ipc->ring);

	if (elem_idx == (uint32)BCM_RING_FULL) {
		MLC_ERROR((MLC_FMT "msg_xfer %s %s %s failure full\n", MLC_S2S_VAL,
		           mlc_ap_name(msg->rtg.mlo_unit),
		           _mlc_s2s_prio_name(msg->rtg.s2s_prio),
		           _mlc_s2s_svc_name(svc_idx)));
		MLC_STATS_EXPR(prod_ipc->stats.fails++);
		return BCME_NORESOURCE;
	}

	/* src and destination address - in nic mode both will be from host ddr
	 * while in fd mode, src will be dongle addr and dst will be host addr
	 */
	dst_u64             = MLC_RING_ELEM_HADDR_U64(&prod_ipc->ring, elem_idx);
	src_u64             = (uint64)(uintptr)msg;

	s2s_svc             = &s2s->svc[svc_idx];
	s2s_svc->prod_seq_num++;
	msg->svc.svc_idx    = svc_idx;
	msg->svc.seq_num    = s2s_svc->prod_seq_num; // Not true transaction ID

	MLC_XFER_PROD_WAIT(dev->osh, dev->bme_key_d2h, src_u64, dst_u64, msg->bytes);
#if !defined(DONGLEBUILD) && defined(CMWIFI)
	/* CMWIFI platforms don't have coherent caches, do an explicit flush */
	OSL_CACHE_FLUSH(dev->osh, (void*)(dst_u64), msg->bytes);
	OSL_CACHE_FLUSH(dev->osh, (void*)(msg), sizeof(mlc_s2s_msg_t));
#endif /* !DONGLEBUILD && CMWIFI */

	MLC_STATS_EXPR(s2s_svc->stats.bytes     += msg->bytes);
	MLC_STATS_EXPR(s2s_svc->stats.xfers++);

	MLC_STATS_EXPR(prod_ipc->stats.bytes   += msg->bytes);
	MLC_STATS_EXPR(prod_ipc->stats.xfers++);

	// Flush software WR index to MLC, for xfer via peer_prod_wr_idx to peer
	MLC_RING_PROD_PUT_WR(&prod_ipc->ring);

	//prhex("S2S MSG Tx Data", msg->data, msg->bytes);

	return (int) msg->svc.seq_num; // uint8
} // mlc_s2s_msg_xfer

static bool // Process a message through the consumer IPC and handoff to service
mlc_s2s_process_cb(mlc_pgr_t * pgr, void * _msg, uint32 msg_idx, void * cbdata)
{
	mlc_s2s_t     * s2s = (mlc_s2s_t*)cbdata;
	mlc_s2s_msg_t * msg = (mlc_s2s_msg_t*)_msg;
	mlc_s2s_ipc_t * ipc = CONTAINEROF(pgr->ring, mlc_s2s_ipc_t, ring);
	mlc_s2s_svc_t * svc = &s2s->svc[msg->svc.svc_idx];
	S2S_CONSUME_E consumed = S2S_CONSUMED;

	MLC_TRACE((MLC_FMT "process %p %u\n", MLC_S2S_VAL, msg, msg_idx));

	MLC_ASSERT(svc->svc_idx == msg->svc.svc_idx);
	MLC_ASSERT(ipc->peer_unit == pgr->peer_unit);

	svc->cons_seq_num   = msg->svc.seq_num; // save seq_num
	msg->rtg.mlo_unit   = ipc->peer_unit;
	msg->rtg.s2s_prio   = ipc->prio;
#if !defined(DONGLEBUILD) && defined(CMWIFI)
	/* CMWIFI platforms don't have coherent caches, do an invalidate */
	OSL_CACHE_INV(s2s->dev->osh, (void*)(msg->data), msg->bytes);
#endif /* !DONGLEBUILD && CMWIFI */
	_mlc_s2s_msg_dump(msg, svc->svc_idx, svc->cons_seq_num);
	svc->cbfunc(svc->svc_idx, svc->cbdata, msg, &consumed);
	/* e.g. mlc_hwalite_s2s_cmd_recv() */

	if (consumed == S2S_NOT_CONSUMED) {
		msg->svc.svc_idx = svc->svc_idx;
		msg->svc.seq_num = svc->cons_seq_num;

		return FALSE; // msg not consumed
	}

	MLC_STATS_EXPR(svc->stats.bytes += msg->bytes);
	MLC_STATS_EXPR(svc->stats.xfers++);

	return TRUE; // msg consumed
} // mlc_s2s_process_cb

static uint32
mlc_s2s_process(mlc_s2s_t * s2s, uint32 intstatus)
{
	uint32          s2s_regs_idx;         // Iterate through bits in intstatus
	uint32          sys_intstatus_s2s_wr; // S2S WR index update 6bits
	uint32          reschedule = 0;
	mlc_dev_t     * dev = s2s->dev;

	ASSERT(intstatus & MLC_TOP_SYS_INTSTATUS_S2S_WR_MASK);
	ASSERT((intstatus & ~MLC_TOP_SYS_INTSTATUS_S2S_WR_MASK) == 0);

	/* Get the S2S WR index update from sys intstatus */
	sys_intstatus_s2s_wr = BCM_GBF(intstatus, MLC_TOP_SYS_INTSTATUS_S2S_WR);

	MLC_TRACE((MLC_FMT "mlc_s2s_dpc dev::intstatus S2S_WR 0x%08x\n",
		MLC_S2S_VAL, sys_intstatus_s2s_wr));

	// Iterate and process each pending WR index update interrupt
	for (s2s_regs_idx = 0; s2s_regs_idx < MLC_S2S_REGS_MAX; ++s2s_regs_idx)
	{
		uint32 s2s_regs_bitmap = (1 << s2s_regs_idx); // bit index to bitmap
		if (sys_intstatus_s2s_wr & s2s_regs_bitmap)   // bit is set in wr bitmap
		{
			uint32 apix = MLC_S2S_REGS_PEER(s2s_regs_idx);
			uint32 prio = MLC_S2S_REGS_PRIO(s2s_regs_idx);

			/* Takes most MLC_LOCAL_CONSUME_TIME_MAX times each round */
			if (mlc_local_consume(dev, &s2s->pgr[apix][prio], s2s->budget[prio],
				mlc_s2s_process_cb, s2s)) {
				reschedule |= s2s_regs_bitmap;
			}

			sys_intstatus_s2s_wr &= ~s2s_regs_bitmap; // clear bit in bitmap
		}

		if (sys_intstatus_s2s_wr == 0U) break;

		/* Reschedule worklet if out of time */
		if (worklet_should_stop(dev->osh, NULL)) {
			reschedule |= sys_intstatus_s2s_wr;
			break;
		}
	}

	/* Reschedule if needed */
	return BCM_SBF(reschedule, MLC_TOP_SYS_INTSTATUS_S2S_WR);
} // mlc_s2s_process

/**
 * Interrupt handler for processing top level MLC S2S consumer write index update interrupts
 * (MLC_INTSTATUS.S2S_X_INT).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mlc_handler_s2s_top(uint32 intstatus, void *cbdata)
{
	mlc_s2s_t *s2s = (mlc_s2s_t*)cbdata;

	/* Process pending S2S indications, reschedule if needed */
	return mlc_s2s_process(s2s, intstatus);
}

#if defined(MLC_TEST_BUILD)

static void
__XXX_hexprint_offset(uint8 * buf, int len, int offset)
{
	int i;
	int gap;
	const uint8 *ch;
	printf("%05d   ", offset);                  // offset
	ch = buf;                                   // hex
	for (i = 0; i < len; i++) {
		printf("%02x ", *ch);
		ch++;
		if (i == 7) printf(" ");                // space after 8th byte
	}
	if (len < 8) printf(" ");                   // line less than 8 bytes
	if (len < 16) {                             // if not full line
		gap = 16 - len;                         // fill hex gap with spaces
		for (i = 0; i < gap; i++) printf("   ");
	}
	printf("   ");
	ch = buf;                                   // ascii, if printable
	for (i = 0; i < len; i++) {
		if (bcm_isprint(*ch))
			printf("%c", *ch);
		else
			printf(".");
		ch++;
	}
	printf("\n");
	return;
}	// __XXX_hexprint_offset

static void
__XXX_hexprint(uint8 *buf, int len)
{
	int len_rem = len;
	int line_width = 16;                    // number of bytes per line
	int line_len;
	int offset = 0;                         // zero-based offset counter
	uint8 *ch = buf;
	if (len <= 0) return;
	if (len <= line_width) {                // data fits on one line
		__XXX_hexprint_offset(ch, len, offset);
		return;
	}
	for (;;) {                            // data spans multiple lines
		line_len = line_width % len_rem;    // compute current line length
		__XXX_hexprint_offset(ch, line_len, offset);
		len_rem = len_rem - line_len;       // compute total remaining
		ch = ch + line_len;                 // shift to remaining bytes
		offset = offset + line_width;       // add offset
		if (len_rem <= line_width) {        // line width chars or less
			__XXX_hexprint_offset(ch, len_rem, offset);
			break;
		}
	}
	return;
}   // hexprint()

// Data size in a MLC message
#define MLC_S2S_MSGSZ_LO_DATA_SZ (MLC_S2S_MSGSZ_LO - sizeof(mlc_s2s_msg_t))
#define MLC_S2S_MSGSZ_HI_DATA_SZ (MLC_S2S_MSGSZ_HI - sizeof(mlc_s2s_msg_t))
typedef	union s2s_msg_test {
	mlc_s2s_msg_t hdr;
	uint8         buf_lo[MLC_S2S_MSGSZ_LO];
	uint8         buf_hi[MLC_S2S_MSGSZ_HI];
} s2s_msg_test_t;
s2s_msg_test_t s2s_msg_test_g[MLC_UNIT_MAX];

#define MLC_S2S_WL_SYS(s2s_wl_sys, svc_idx) \
({ \
	uint8 *_wl_sys; \
	ASSERT((s2s_wl_sys)); \
	ASSERT((svc_idx) < MLC_S2S_SVC_MAX); \
	_wl_sys = (((uint8 *)(s2s_wl_sys)) + ((svc_idx) * sizeof(wl_sys_t))); \
	(wl_sys_t *)_wl_sys; \
})

int
mlc_s2s_test_prod(mlc_dev_t *dev, enum mlc_s2s_svc_e svc_idx,
	uint32 peer_unit, enum mlc_s2s_prio_e s2s_prio, uint32 bytes, uint32 offset);

int
mlc_s2s_test_prod(mlc_dev_t *dev, enum mlc_s2s_svc_e svc_idx,
	uint32 peer_unit, enum mlc_s2s_prio_e s2s_prio, uint32 bytes, uint32 offset)
{
#ifdef DONGLEBUILD
	int               idx, avail, seq_num;
#else
	int               avail, seq_num;
#endif /* ! DONGLEBUILD */
	uint8           * src;
	uint8           * dst;
	s2s_msg_test_t  * msg = &s2s_msg_test_g[dev->ap_unit];
	wl_sys_t        * wl_sys = MLC_S2S_WL_SYS(dev->s2s.wl_sys, svc_idx);
	const uint32      msg_data_sz_max
	                = (s2s_prio == MLC_S2S_PRIO_LO)
	                ? MLC_S2S_MSGSZ_LO_DATA_SZ : MLC_S2S_MSGSZ_HI_DATA_SZ;

	MLC_ASSERT(svc_idx < MLC_S2S_SVC_MAX);
	MLC_ASSERT((peer_unit != mlo_unit(dev)) && (peer_unit < dev->max_unit));
	MLC_ASSERT(s2s_prio < MLC_S2S_PRIO_MAX);
	MLC_ASSERT((offset + bytes) <= msg_data_sz_max);

	BCM_REFERENCE(msg_data_sz_max);

	// Avail space in S2S ring
	avail = mlc_s2s_prod_avail(dev, peer_unit, s2s_prio, FALSE);
	if (avail <= 0) { // No space, bail out
		MLC_PRINT("=== S2S %s XMIT: NO RESOURCE peer %u prio %u\n",
			_mlc_s2s_svc_name(svc_idx), peer_unit, s2s_prio);
		return BCME_NORESOURCE;
	}

	// Build the message: use the pre-composed wl_sys::state
	src = wl_sys->state.u8 + offset;
	dst = msg->hdr.data;

	msg->hdr.rtg.mlo_unit = peer_unit;
	msg->hdr.rtg.s2s_prio = s2s_prio;
	msg->hdr.bytes        = sizeof(mlc_s2s_msg_t) + bytes;
	msg->hdr.context      = offset; // send offset
#ifdef DONGLEBUILD
	for (idx = 0; idx < bytes; ++idx, ++src, ++dst) { *dst = *src; }
#else
	memcpy(dst, src, bytes);
#endif /* ! DONGLEBUILD */

	MLC_PRINT("=== S2S %s XMIT MESSAGE" MLC_S2S_MSG_RTG_FMT "\n",
		_mlc_s2s_svc_name(svc_idx), MLC_S2S_MSG_VAL(&msg->hdr));
	seq_num = mlc_s2s_msg_xfer(dev, svc_idx, &msg->hdr); // cannot fail
	wl_sys->tx_cnt++;
	MLC_PRINT("=== S2S %s TEST SUCCESS: seq_num %u Rx %u Tx %u\n",
		_mlc_s2s_svc_name(wl_sys->svc_idx), seq_num,
		wl_sys->rx_cnt, wl_sys->tx_cnt);

	return BCME_OK;
}	// mlc_s2s_test_prod

static int // Audit received S2S message, and produce response if svc_idx == mlo_unit
_mlc_s2s_test_cons(uint32 svc_idx, wl_sys_t * wl_sys, mlc_s2s_msg_t * msg)
{
	uint8 * src, * dst;
	uint16 bytes;
	uint32 idx;
	uint32 msg_data_sz_max;
	uint32 offset = msg->context;

	MLC_PRINT("=== S2S %s RECV MESSAGE" MLC_S2S_MSG_RTG_FMT "\n",
		_mlc_s2s_svc_name(svc_idx), MLC_S2S_MSG_VAL(msg));
	msg_data_sz_max = (msg->rtg.s2s_prio == MLC_S2S_PRIO_LO)
	                ? MLC_S2S_MSGSZ_LO_DATA_SZ : MLC_S2S_MSGSZ_HI_DATA_SZ;

	MLC_ASSERT(wl_sys->self == wl_sys);
	// Data bytes in a MLC message
	bytes = msg->bytes - sizeof(mlc_s2s_msg_t);
	MLC_ASSERT(bytes <= msg_data_sz_max);
	MLC_ASSERT((bytes + offset) <= WL_SYS_STATE_BYTES);

	BCM_REFERENCE(msg_data_sz_max);

	src = msg->data;
	dst = wl_sys->state.u8 + offset;

	for (idx = 0; idx < bytes; ++idx, ++src, ++dst) {
		if (*src == *dst) continue;
		MLC_PRINT("\tS2S %s AUDIT FAILURE: mis-match index %u\n",
			_mlc_s2s_svc_name(svc_idx), idx);
		printf("\tSrc_Message:\n");
		__XXX_hexprint(msg->data, bytes);
		printf("\tDst_WlState:\n");
		__XXX_hexprint(wl_sys->state.u8 + offset, bytes);
		return BCME_ERROR;
	}

	wl_sys->rx_cnt++;
	MLC_PRINT("=== S2S %s TEST SUCCESS: Rx %u Tx %u\n",
		_mlc_s2s_svc_name(wl_sys->svc_idx), wl_sys->rx_cnt, wl_sys->tx_cnt);

	// In test, if the receiving service index matches MLO unit, then reply
	if (mlo_unit(wl_sys->dev) == (int)svc_idx) {
		mlc_s2s_test_prod(wl_sys->dev, svc_idx, msg->rtg.mlo_unit, msg->rtg.s2s_prio,
		                  bytes, offset);
	}

	return BCME_OK;
}	// _mlc_s2s_test_cons

static void
mlc_s2s_svc_sys_cb(uint32 svc_idx, void * svc_cbdata, mlc_s2s_msg_t * msg,
	S2S_CONSUME_E *consumed)
{
	_mlc_s2s_test_cons(svc_idx, (wl_sys_t*)svc_cbdata, msg);
}	// wl_svc_sys_cb

static void
wl_svc_scb_cb(uint32 svc_idx, void * svc_cbdata, mlc_s2s_msg_t * msg,
	S2S_CONSUME_E *consumed)
{
	_mlc_s2s_test_cons(svc_idx, (wl_sys_t*)svc_cbdata, msg);
}	// wl_svc_scb_cb

static void
wl_svc_pkt_cb(uint32 svc_idx, void * svc_cbdata, mlc_s2s_msg_t * msg,
	S2S_CONSUME_E *consumed)
{
	_mlc_s2s_test_cons(svc_idx, (wl_sys_t*)svc_cbdata, msg);
}	// wl_svc_pkt_cb

static void
wl_svc_gen_cb(uint32 svc_idx, void * svc_cbdata, mlc_s2s_msg_t * msg,
	S2S_CONSUME_E *consumed)
{
	_mlc_s2s_test_cons(svc_idx, (wl_sys_t*)svc_cbdata, msg);
}	// wl_svc_gen_cb

static int
BCMATTACHFN(wl_mlc_attach)(mlc_dev_t * dev, mlc_s2s_t * s2s,
                           wl_sys_t * wl_sys, enum mlc_s2s_svc_e svc_idx)
{
	uint32 i;

	memset(wl_sys, 0, sizeof(wl_sys_t));
	wl_sys->self    = wl_sys;
	wl_sys->svc_idx = svc_idx;
	wl_sys->dev     = dev;
	wl_sys->s2s     = s2s;

	switch (svc_idx)
	{
		case MLC_S2S_SVC_SYS: // u8 data with incrementing values
			for (i = 0; i < WL_SYS_STATE_BYTES; ++i) {
				wl_sys->state.u8[i] = i;
			}
			mlc_s2s_svc_config(dev, MLC_S2S_SVC_SYS, mlc_s2s_svc_sys_cb, wl_sys);
			break;
		case MLC_S2S_SVC_SPARE: // checkerboard
			for (i = 0; i < WL_SYS_STATE_WORDS; ++i) {
				wl_sys->state.u32[i] = (i % 2) ? 0xa5a5a5a5 : 0x5a5a5a5a;
			}
			mlc_s2s_svc_config(dev, MLC_S2S_SVC_SPARE, wl_svc_scb_cb, wl_sys);
			break;
		case MLC_S2S_SVC_BSS: // All 0xFF
			memset(wl_sys->state.u8, 0xFF, WL_SYS_STATE_BYTES);
			mlc_s2s_svc_config(dev, MLC_S2S_SVC_BSS, wl_svc_pkt_cb, wl_sys);
			break;
		case MLC_S2S_SVC_GEN: // All 0x0
			memset(wl_sys->state.u8, 0x0, WL_SYS_STATE_BYTES);
			mlc_s2s_svc_config(dev, MLC_S2S_SVC_GEN, wl_svc_gen_cb, wl_sys);
			break;
	}

	return BCME_OK;

}	// wl_mlc_attach

void
mlc_s2s_test(mlc_s2s_t * s2s, uint32 mlo_bitmap, int argc, char *argv[])
{
	char  * p;
	int     bcme = BCME_OK, _line_;
	uint32  i, peer_unit, bytes, offset, count;
	enum mlc_s2s_svc_e svc_idx;
	enum mlc_s2s_prio_e s2s_prio;
	mlc_dev_t * dev = MLC_DEV(s2s); // audits s2s pointer

	MLC_PRINT(MLC_FMT "mlc_s2s_test mlo_bitmap 0x%08x argc %u\n",
		MLC_S2S_VAL, mlo_bitmap, argc);

#define GOTO_MLC_S2S_TEST_INVALID \
	{ _line_ = __LINE__; goto mlc_s2s_test_invalid; }

	/* -t prod <svc_idx> <prio> <bytes> <offset> <count> */
	if (argc < 6) GOTO_MLC_S2S_TEST_INVALID
	p = argv[0];
	if (strcmp(p, "prod")) GOTO_MLC_S2S_TEST_INVALID

	svc_idx  = bcm_strtoul(argv[1], NULL, 0);
	s2s_prio = bcm_strtoul(argv[2], NULL, 0);
	bytes    = bcm_strtoul(argv[3], NULL, 0);
	offset   = bcm_strtoul(argv[4], NULL, 0);
	count    = bcm_strtoul(argv[5], NULL, 0);

	if (svc_idx  >= MLC_S2S_SVC_MAX) GOTO_MLC_S2S_TEST_INVALID
	if (s2s_prio >= MLC_S2S_PRIO_MAX) GOTO_MLC_S2S_TEST_INVALID
	if (s2s_prio == MLC_S2S_PRIO_LO) {
		if (bytes > MLC_S2S_MSGSZ_LO_DATA_SZ) GOTO_MLC_S2S_TEST_INVALID
	} else {     // MLC_S2S_PRIO_HI
		if (bytes > MLC_S2S_MSGSZ_HI_DATA_SZ) GOTO_MLC_S2S_TEST_INVALID
	}
	if ((bytes + offset) > WL_SYS_STATE_BYTES) GOTO_MLC_S2S_TEST_INVALID

	clrbit(&mlo_bitmap, mlo_unit(s2s->dev)); // exclude self

	for (peer_unit = 0; peer_unit < dev->max_unit; ++peer_unit)
	{
		if (!isset(&mlo_bitmap, peer_unit)) continue;

		printf("\tMLC S2S TEST PROD: %s %s %s"
		       " bytes<%u> offset<%u> count<%u>\n",
		       mlc_ap_name(peer_unit), _mlc_s2s_svc_name(svc_idx),
		       _mlc_s2s_prio_name(s2s_prio), bytes, offset, count);

		for (i = 0; i < count; ++i) {
			bcme = mlc_s2s_test_prod(s2s->dev, svc_idx, peer_unit, s2s_prio,
			                         bytes, offset);
			if (bcme != BCME_OK) {
				printf("\tMLC S2S TEST PROD: peer<%u> overflow\n", peer_unit);
				break;
			}
		}
		printf("\tMLC S2S TEST PROD: success count<%u>\n", i);
	}

	return;

mlc_s2s_test_invalid:
	BCM_REFERENCE(_line_);
	MLC_ERROR((MLC_FMT "%d. Invalid arguments!\n", MLC_S2S_VAL, _line_));
} // mlc_s2s_test

int // Must be invoked BEFORE bind!
BCMATTACHFN(mlc_s2s_test_attach)(mlc_dev_t * dev, mlc_s2s_t * s2s)
{
	int bcme = BCME_OK;
	enum mlc_s2s_svc_e svc_idx;

	for (svc_idx = 0; svc_idx < MLC_S2S_SVC_MAX; svc_idx++)
		bcme += wl_mlc_attach(dev, s2s,
				MLC_S2S_WL_SYS(s2s->wl_sys, svc_idx),
				svc_idx);
	return bcme;

} // mlc_s2s_test_attach
#endif /* MLC_TEST_BUILD */
