/*
 * +--------------------------------------------------------------------------+
 * MLC mailbox messaging over PCIE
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
 * $Id: mlc_ipc.c 879434 2026-09-23 01:42:26Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * +--------------------------------------------------------------------------+
 */
#include <typedefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <hndsoc.h>
#include <pcicfg.h>
#include <bcmdevs.h>
#include <bcm_context.h>
#include <bcm_btrace.h>
#include <bcm_pcie_bar.h>
#include <mlc_defs.h>
#include <mlc_lib.h>
#include <mlc_services.h>
#include <wlc.h>
#include <wlc_macdbg.h>

// Crosscheck mlc_export.h and MLC Core Rev definitions in mlc_defs.h
#if (MLC_ACCESS_DMA_MAX > MLC_IPC_OEMEM_SIZE)
#error "MLC IPC OEMEM size invalid"
#endif

//  Topology of TRS ID used by MLC over PCIE. MAP always uses Logical MLO AP ID 0
static const mlc_ipc_mbox_t // Table of TRS IDs used by initiator and responder
BCMATTACHMLODATA(mlc_ipc_topology)[MLC_UNIT_MAX][MLC_UNIT_MAX] =
{   //  MAP is AAP#0
	{   // self MAP0 to peers AAP1, AAP2 and AAP3. Undefined MAP0[self == peer]
		{.self_unit = 0, .peer_unit = 0, .initiator = -1, .responder = -1 },
		{.self_unit = 0, .peer_unit = 1, .initiator =  0, .responder =  1 },
		{.self_unit = 0, .peer_unit = 2, .initiator =  2, .responder =  3 },
		{.self_unit = 0, .peer_unit = 3, .initiator =  4, .responder =  5 }
	},
	{   // self AAP1 to peers MAP0, AAP2 and AAP3. Undefined AAP1[self == peer]
		{.self_unit = 1, .peer_unit = 0, .initiator =  1, .responder =  0 },
		{.self_unit = 1, .peer_unit = 1, .initiator = -1, .responder = -1 },
		{.self_unit = 1, .peer_unit = 2, .initiator =  4, .responder =  5 },
		{.self_unit = 1, .peer_unit = 3, .initiator =  2, .responder =  3 }
	},
	{   // self AAP2 to peers MAP0, AAP1 and AAP3. Undefined AAP2[self == peer]
		{.self_unit = 2, .peer_unit = 0, .initiator =  3, .responder =  2 },
		{.self_unit = 2, .peer_unit = 1, .initiator =  5, .responder =  4 },
		{.self_unit = 2, .peer_unit = 2, .initiator = -1, .responder = -1 },
		{.self_unit = 2, .peer_unit = 3, .initiator =  0, .responder =  1 }
	},
	{   // self AAP3 to peers MAP0, AAP1 and AAP2. Undefined AAP3[self == peer]
		{.self_unit = 3, .peer_unit = 0, .initiator =  5, .responder =  4 },
		{.self_unit = 3, .peer_unit = 1, .initiator =  3, .responder =  2 },
		{.self_unit = 3, .peer_unit = 2, .initiator =  1, .responder =  0 },
		{.self_unit = 3, .peer_unit = 3, .initiator = -1, .responder = -1 }
	}
}; // mlc_ipc_topology

/*
 * +--------------------------------------------------------------------------+
 *  IPC device driver debug routines
 * +--------------------------------------------------------------------------+
 */

// Debug printing of enums
static const char * __mlc_ipc_role_str[mlc_ipc_role_max_e + 1] =
	{ "UNKN", "INIT", "RESP", "INVD" };
static const char *
_mlc_ipc_role_name(const uint32 ipc_role)
{
	return (ipc_role < mlc_ipc_role_max_e) ?
		__mlc_ipc_role_str[ipc_role] : __mlc_ipc_role_str[mlc_ipc_role_max_e];
} // _mlc_ipc_role_name

// Debug printing of enums used in mlc_access()
static const char * __mlc_access_op_str[mlc_access_op_max_e + 1] =
	{ "RD", "WR", "PZ", "PL", "??" };
static const char *
_mlc_access_op_name(const mlc_access_op_t access_op)
{
	return (access_op < mlc_access_op_max_e)
		? __mlc_access_op_str[access_op]
		: __mlc_access_op_str[mlc_access_op_max_e];
} // _mlc_access_op_name

static const char * __mlc_addr_type_str[mlc_addr_type_max_e + 1] =
	{ "REG", "MEM", "DMA", "TBL", "INV" };
static const char *
_mlc_addr_type_name(const mlc_access_addr_t addr_type)
{
	return (addr_type < mlc_addr_type_max_e)
		?  __mlc_addr_type_str[addr_type]
		: __mlc_addr_type_str[mlc_addr_type_max_e];
} // _mlc_addr_type_name

// Debug printing of enums used in mlc_sync()
static const char * __mlc_sync_mode_str[mlc_sync_mode_max_e + 1] =
	{ "MLC", "ISR", "DPC", "EVT", "UNK" };
static const char *
_mlc_sync_mode_name(const mlc_sync_mode_t sync_mode)
{
	return (sync_mode < mlc_sync_mode_max_e)
		? __mlc_sync_mode_str[sync_mode]
		: __mlc_sync_mode_str[mlc_sync_mode_max_e];
} // _mlc_sync_mode_name

static const char * __mlc_sync_svc_str[mlc_sync_svc_max_e + 1] =
	{ "HIST", "DUMP", "TIME", "HALT", "UMAC", "URPC", "UNKN" };
const char *
mlc_sync_svc_name(const mlc_sync_svc_t svc_idx)
{
	return (svc_idx < mlc_sync_svc_max_e)
		? __mlc_sync_svc_str[svc_idx]
		: __mlc_sync_svc_str[mlc_sync_svc_max_e];
} // mlc_sync_svc_name

static const char *__mlc_svc_queue_name[MLC_SYNC_SVC_QUEUE_MAX + 1] =
	{ "DPC", "EVT", "UNK" };
static const char *
_mlc_sync_svc_queue_name(const uint32 svc_queue_idx)
{
	return (svc_queue_idx < MLC_SYNC_SVC_QUEUE_MAX)
		? __mlc_svc_queue_name[svc_queue_idx]
		: __mlc_svc_queue_name[MLC_SYNC_SVC_QUEUE_MAX];
} // _mlc_sync_svc_queue_name

uintptr _mlc_ipc_static(void);
uintptr // avoid compiler warns of above static
_mlc_ipc_static(void)
{
	return (uintptr)_mlc_ipc_role_name(mlc_ipc_role_max_e)
	     + (uintptr)_mlc_access_op_name(mlc_access_op_max_e)
	     + (uintptr)_mlc_addr_type_name(mlc_addr_type_max_e)
	     + (uintptr)_mlc_sync_mode_name(mlc_sync_mode_max_e)
	     + (uintptr)_mlc_sync_svc_queue_name(MLC_SYNC_SVC_QUEUE_MAX);
} // __mlc_ipc_static

static void // Dump a MLC IPC Transaction state
BCMPAGEABLEFN(_mlc_ipc_trans_dump)(mlc_ipc_trans_t * trans, struct bcmstrbuf * b)
{
	MLC_BPRINT(b, "  [%s] peer %s mbox %d flag 0x%x word 0x%08x regs %p\n"
		"          RQST_TRS 0x%08x 0x%08x 0x%08x 0x%08x\n"
		"          RESP_TRS 0x%08x 0x%08x 0x%08x 0x%08x\n",
		_mlc_ipc_role_name(trans->mlo_role),
		mlc_ap_name(trans->peer_unit), trans->trs_id,
		trans->flag, trans->cmd_word, trans->mbox_regs,
		trans->trs_rqst.u32[0], trans->trs_rqst.u32[1],
		trans->trs_rqst.u32[2], trans->trs_rqst.u32[3],
		trans->trs_resp.u32[0], trans->trs_resp.u32[1],
		trans->trs_resp.u32[2], trans->trs_resp.u32[3]);

	// stats.fail_cnt and stats.loop_hwm are not applicable to responder
	MLC_STATS_EXPR(MLC_BPRINT(b,
		"           :STATS: requests %u responses %u sync fail %u loop hwm %u\n",
		trans->stats.rqst_cnt, trans->stats.resp_cnt,
		trans->stats.fail_cnt, trans->stats.loop_hwm));
	MLC_STATS_ZERO(trans->stats.rqst_cnt);
	MLC_STATS_ZERO(trans->stats.resp_cnt);
	MLC_STATS_ZERO(trans->stats.fail_cnt);
	MLC_STATS_ZERO(trans->stats.loop_hwm);

	// RTT
	if (trans->mlo_role == mlc_ipc_role_initiator_e) {
		MLC_STATS_EXPR(MLC_BPRINT(b,
			"           :RTT: hwm %u us w[0] 0x%08x w[1] 0x%08x\n",
			trans->rtt.hwm, trans->rtt.word0, trans->rtt.word1));
		MLC_STATS_ZERO(trans->rtt.hwm);
		MLC_STATS_ZERO(trans->rtt.word0);
		MLC_STATS_ZERO(trans->rtt.word1);
	}

	MLC_BPRINT(b,
		"           :RETRY: cnt %u max %u tot %u prev_seq %u\n",
		trans->rty.cnt, trans->rty.cnt_max,
		trans->rty.cnt_tot, trans->rty.prev_seq);
	trans->rty.cnt_max = 0;

	// WAR
	MLC_STATS_EXPR(MLC_BPRINT(b,
		"           :WAR: ipcmem %u drop_presp %u reset %u\n",
		trans->war.ipcmem_cnt, trans->war.drop_presp_cnt,
		trans->war.reset_cnt));
		MLC_STATS_ZERO(trans->war.ipcmem_cnt);
		MLC_STATS_ZERO(trans->war.drop_presp_cnt);
		MLC_STATS_ZERO(trans->war.reset_cnt);

#if defined(MLC_IPC_INIHIST)
	if ((trans->mlo_role == mlc_ipc_role_initiator_e) && (trans->hist.base)) {
		int32              elem_idx;
		mlc_ipc_trs_t    * hist;

		MLC_BPRINT(b, "           :ini_hist.idx [%u]\n", trans->hist.idx);
		for (elem_idx = 0; elem_idx < trans->hist.depth; elem_idx++) {
			hist = trans->hist.base + elem_idx;
			MLC_BPRINT(b,
				"           :[%03u] TRS:0x%08x/0x%08x/0x%08x/0x%08x\n",
				elem_idx, hist->word0, hist->word1, hist->word2, hist->word3);
		}
	}
#endif /* MLC_IPC_INIHIST */
} // _mlc_ipc_trans_dump

#if defined(MLC_IPC_RSP_RTT)
static void
BCMPAGEABLEFN(_mlc_ipc_svc_queue_dump)(mlc_ipc_svc_queue_t * queue, struct bcmstrbuf * b)
{
	int                     i, elem_idx;
	mlc_ipc_trs_t         * trs_rqst;
	mlc_ipc_trs_svc_t     * svc_elem;
	uint                    us[3], ms[3], sec[3];
	uint                    delta_ms[2], delta_sec[2];
	uint32                  delta;

	for (elem_idx = 0; elem_idx < queue->depth; elem_idx++) {
		svc_elem = queue->base + elem_idx;
		trs_rqst = &svc_elem->trs_rqst;
		for (i = 0; i < 3; i++) {
			us[i] = svc_elem->u32[i] % 1000;
			ms[i] = svc_elem->u32[i] / 1000;
			sec[i] = ms[i] / 1000;
			ms[i] -= sec[i] * 1000;
		}
		for (i = 0; i < 2; i++) {
			delta = svc_elem->u32[i+1] - svc_elem->u32[i];
			delta_ms[i] = delta / 1000;
			delta_sec[i] = delta_ms[i] / 1000;
			delta_ms[i] -= delta_sec[i] * 1000;
		}
		MLC_BPRINT(b,
			"           :[%03u] TRS:0x%08x/0x%08x/0x%08x/0x%08x, "
			"RTT:%04u.%03u.%03u/%04u.%03u.%03u/%04u.%03u.%03u "
			"%04u.%03u %04u.%03u\n", elem_idx, trs_rqst->word0,
			trs_rqst->word1, trs_rqst->word2, trs_rqst->word3,
			sec[0], ms[0], us[0], sec[1], ms[1], us[1], sec[2], ms[2], us[2],
			delta_sec[0], delta_ms[0], delta_sec[1], delta_ms[1]);
	}
}
#endif /* MLC_IPC_RSP_RTT */

#if defined(MLC_DUMP_BUILD)
static void // Dump a MLC IPC Service entity
BCMPAGEABLEFN(_mlc_ipc_svc_dump)(mlc_ipc_svc_t * svc, struct bcmstrbuf * b)
{
	if (svc == NULL)
		return;

	MLC_BPRINT(b, "    %u %s" MLC_CB_FMT " rqst %s sync %s\n",
		svc->svc_idx, mlc_sync_svc_name(svc->svc_idx),
		(uintptr)svc->cbfunc, svc->cbdata,
		mlc_ap_name(svc->rqst_unit), _mlc_sync_mode_name(svc->sync_mode));
	MLC_STATS_EXPR(MLC_BPRINT(b, "           :STATS: exec %u fail %u\n",
		svc->stats.exec_cnt, svc->stats.fail_cnt));
	MLC_STATS_ZERO(svc->stats.exec_cnt);
	MLC_STATS_ZERO(svc->stats.fail_cnt);
} // _mlc_ipc_svc_dump

void // Dump the MLC IPC driver state and IPC block registers
BCMPAGEABLEFN(mlc_ipc_dump)(mlc_ipc_t * ipc, struct bcmstrbuf * b,
             bool verbose, bool regs_dump, uint32 ipc_bitmap)
{
	uint32          idx;
	int             mlo_unit;
	mlc_dev_t     * dev     = MLC_DEV(ipc);

	MLC_BPRINT(b, MLC_FMT "enab_bitmap 0x%04x initiator 0x%x responder 0x%x\n",
		MLC_VAL(dev, MLC_IPC), ipc->enab_bitmap,
		ipc->initiator_trs_bitmap, ipc->responder_trs_bitmap);

	if (regs_dump) mlc_ipc_regs_dump(ipc, b, ipc_bitmap);

	if (!ipc->enab_bitmap)
		return;

	for (idx = 0; idx < MLC_SYNC_SVC_QUEUE_MAX; ++idx) {
		mlc_ipc_svc_queue_t * svc_queue = &ipc->svc_queue[idx];
		MLC_BPRINT(b, "      %s  queue   %p WR %u RD %u depth %u\n",
			_mlc_sync_svc_queue_name(idx), svc_queue->base,
			svc_queue->ring.write, svc_queue->ring.read, svc_queue->depth);
		MLC_STATS_EXPR(MLC_BPRINT(b,
			"           :STATS: enqueue %u dequeue %u\n",
			svc_queue->stats.enqueue_cnt, svc_queue->stats.dequeue_cnt));
#if defined(MLC_IPC_RSP_RTT)
		MLC_BPRINT(b,
			"           :RTT_GET: hwm %u us w[0] 0x%08x w[1] 0x%08x\n",
			svc_queue->rtt_get.hwm, svc_queue->rtt_get.word0,
			svc_queue->rtt_get.word1);
		MLC_BPRINT(b,
			"           :RTT_EXT: hwm %u us w[0] 0x%08x w[1] 0x%08x\n",
			svc_queue->rtt_exe.hwm, svc_queue->rtt_exe.word0,
			svc_queue->rtt_exe.word1);

		MLC_STATS_EXPR({
			if (verbose && svc_queue->stats.enqueue_cnt) {
				_mlc_ipc_svc_queue_dump(svc_queue, b);
			}
		});
#endif /* MLC_IPC_RSP_RTT */
	}

	for (idx = 0; idx < MLC_SYNC_SVC_MAX; ++idx) {
		_mlc_ipc_svc_dump(&ipc->svc[idx], b);
	}

	if (verbose)
	{
		for (mlo_unit = 0; mlo_unit < dev->max_unit; ++mlo_unit) {
			MLC_BPRINT(b, "      %s oemem Local:"
				MLC_UINT_FMT "Mbox:" MLC_UINT_FMT "\n",
				mlc_ap_name(mlo_unit),
				MLC_IPC_OEMEM_LOCAL((uintptr)ipc->oemem[mlo_unit].va),
				MLC_IPC_OEMEM_MBOX((uintptr)ipc->oemem[mlo_unit].va));
		}
		for (idx = 0; idx < MLC_IPC_TRS_ID_MAX; ++idx)
		{
			mlc_ipc_trans_t * trans = ipc->trans[idx];
			if (trans != NULL)
				_mlc_ipc_trans_dump(trans, b);
		}
	} // verbose

} // mlc_ipc_dump
#else
void // Dump the MLC IPC driver state and IPC block registers
BCMPAGEABLEFN(mlc_ipc_dump_ext)(mlc_ipc_t * ipc, struct bcmstrbuf * b)
{
	uint32          idx;
	mlc_dev_t     * dev     = MLC_DEV(ipc);

	MLC_BPRINT(b, MLC_FMT "enab_bitmap 0x%04x initiator 0x%x responder 0x%x\n",
		MLC_VAL(dev, MLC_IPC), ipc->enab_bitmap,
		ipc->initiator_trs_bitmap, ipc->responder_trs_bitmap);

	mlc_ipc_regs_dump(ipc, b, MLC_REG_ALL);

	MLC_STATS_EXPR({
		// Dump DPC queue
		mlc_ipc_svc_queue_t * svc_queue = &ipc->svc_queue[0];
		MLC_BPRINT(b, "      %s  queue   %p WR %u RD %u depth %u\n",
			_mlc_sync_svc_queue_name(0), svc_queue->base,
			svc_queue->ring.write, svc_queue->ring.read, svc_queue->depth);
		MLC_BPRINT(b, "           :STATS: enqueue %u dequeue %u\n",
			svc_queue->stats.enqueue_cnt, svc_queue->stats.dequeue_cnt);
#if defined(MLC_IPC_RSP_RTT)
		MLC_BPRINT(b,
			"           :RTT_GET: hwm %u us w[0] 0x%08x w[1] 0x%08x\n",
			svc_queue->rtt_get.hwm, svc_queue->rtt_get.word0,
			svc_queue->rtt_get.word1);
		MLC_BPRINT(b,
			"           :RTT_EXT: hwm %u us w[0] 0x%08x w[1] 0x%08x\n",
			svc_queue->rtt_exe.hwm, svc_queue->rtt_exe.word0,
			svc_queue->rtt_exe.word1);

		if (svc_queue->stats.enqueue_cnt) {
			_mlc_ipc_svc_queue_dump(svc_queue, b);
		}
#endif /* MLC_IPC_RSP_RTT */
	});

	for (idx = 0; idx < MLC_IPC_TRS_ID_MAX; ++idx) {
		mlc_ipc_trans_t * trans = ipc->trans[idx];
		if (trans != NULL)
			_mlc_ipc_trans_dump(trans, b);
	}
} // mlc_ipc_dump_ext
#endif /* MLC_DUMP_BUILD */

// 36 bytes = 4 + 16 * 2, 2 TRS commands in the group commit
#define MLC_PARTIAL_OEMEM_SZ_36	36

static void
BCMPAGEABLEFN(mlc_ipc_axi_slave_dump)(mlc_ipc_t * ipc, struct bcmstrbuf * b, uint32 ipc_bitmap)
{
	int i, j, mlo_unit;
	mlc_dev_t *dev;
	uint32 ipcmem_base;
	uintptr axi_mem_addr;
	/* Fixed 192-byte scratch buffer, fully overwritten by MLC_RD_MEM32()
	 * before every read below; a stack local avoids a malloc/free pair on
	 * this trap-time dump path (see hnd_trap_notify()).
	 */
	mlc_ipc_mem_t ipc_mem = {{ 0 }};
	pcie_bar_window_saved_t saved UNUSED_VAR = { 0 };
	uchar *oemem;

	if (!ipc)
		return;

	dev = MLC_DEV(ipc);

#if !defined(DONGLEBUILD)
	if (BUSTYPE(dev->sih->bustype) == PCI_BUS) {
		/* Config to IPC memory */
		axi_mem_addr = (uintptr)pcie_bar_window_switch(dev->osh,
			PCIE_BAR(0), PCIE_BAR_WINDOW(4),
			MLC_AXI_BASE_ADDR(dev->osh, dev->corerev,
				dev->chip_id) + MLC_AXI_IPCMEM_OFFSET,
			PCIE_BAR_ATTR_NONE, &saved);
	} else
#endif
	{
		MLC_ASSERT(ipc->mlc_axi_slave_addr != NULL);
		axi_mem_addr = (uintptr)(ipc->mlc_axi_slave_addr + MLC_AXI_IPCMEM_OFFSET);
	}
	ipcmem_base = MLC_AXI_BASE_ADDR(dev->osh, dev->corerev, dev->chip_id) +
		MLC_AXI_IPCMEM_OFFSET;

	MLC_RD_MEM32(MLC_IPC, mlc_ipc_mem_t, axi_mem_addr, &ipc_mem);

	for (i = 0; i < MLC_MBOX_MAX; ++i)
	{
		if (isclr(&ipc_bitmap, i)) continue;

		MLC_BPRINT(b,
			"  IPCMEM [i=%u] size %u offset 0x%04x ipc_bitmap 0x%04x\n",
			i, (uint32)sizeof(mlc_mbox_mem_t),
			(uint32)OFFSETOF(mlc_ipc_mem_t, mbox[i]), (1 << i));
		for (j = 0; j < MLC_TRS_U32_MAX; j++) {
			MLC_BPRINT(b, "\t <0x%08x>  [0x%08x %10u] tx.w[%d]\n",
				ipcmem_base, ipc_mem.mbox[i].tx.w[j],
				ipc_mem.mbox[i].tx.w[j], j);
			ipcmem_base += 4;
		}
		for (j = 0; j < MLC_TRS_U32_MAX; j++) {
			MLC_BPRINT(b, "\t <0x%08x>  [0x%08x %10u] rx.w[%d]\n",
				ipcmem_base, ipc_mem.mbox[i].rx.w[j],
				ipc_mem.mbox[i].rx.w[j], j);
			ipcmem_base += 4;
		}
	} // iterate MLC_MBOX_MAX

	// Dump partial MLC slave OEMEM content.
#if !defined(DONGLEBUILD)
	if (BUSTYPE(dev->sih->bustype) == PCI_BUS) {
		/* Config to OE memory */
		axi_mem_addr = (uintptr)pcie_bar_window_set(dev->osh,
			PCIE_BAR(0), PCIE_BAR_WINDOW(4),
			MLC_AXI_BASE_ADDR(dev->osh, dev->corerev, dev->chip_id) +
				MLC_AXI_OEMEM_OFFSET,
			PCIE_BAR_ATTR_NONE);
	} else
#endif
	{
		MLC_ASSERT(ipc->mlc_axi_slave_addr != NULL);
		axi_mem_addr = (uintptr)(ipc->mlc_axi_slave_addr + MLC_AXI_OEMEM_OFFSET);
	}
	ipcmem_base = MLC_AXI_BASE_ADDR(dev->osh, dev->corerev, dev->chip_id) +
		MLC_AXI_OEMEM_OFFSET;

	MLC_ASSERT(sizeof(mlc_ipc_mem_t) >= MLC_PARTIAL_OEMEM_SZ_36);
	for (i = 0; i < 4; ++i)
	{
		MLC_RD_MEM32(MLC_IPC, mlc_ipc_mem_t, axi_mem_addr, &ipc_mem);
		MLC_BPRINT(b, "  IPCOEMEM : <0x%08x>\n", ipcmem_base);
		MLC_BPRHEX(b, NULL, &ipc_mem.u8[0], MLC_PARTIAL_OEMEM_SZ_36);
		axi_mem_addr += MLC_AXI_OEMEM_SZ;
		ipcmem_base += MLC_AXI_OEMEM_SZ;
	}

	// Dump partial CPU OEMEM content
	for (mlo_unit = 0; mlo_unit < dev->max_unit; ++mlo_unit) {
		if (!ipc->oemem[mlo_unit].va)
			continue;
		oemem = (uchar *)MLC_IPC_OEMEM_LOCAL((uintptr)ipc->oemem[mlo_unit].va);
		MLC_BPRINT(b, "  %s OEMEM Local :" MLC_UINT_FMT "\n",
			mlc_ap_name(mlo_unit),
			MLC_IPC_OEMEM_LOCAL((uintptr)ipc->oemem[mlo_unit].va));
		MLC_BPRHEX(b, NULL, oemem, MLC_PARTIAL_OEMEM_SZ_36);
	}

#if !defined(DONGLEBUILD)
	if (BUSTYPE(dev->sih->bustype) == PCI_BUS) {
		pcie_bar_window_restore(dev->osh, &saved);
	}
#endif
}

#define MLC_BPR_REG_TRS(_buf_, _trs_) \
	MLC_BPR_REG(_buf_, _trs_, w[0]); \
	MLC_BPR_REG(_buf_, _trs_, w[1]); \
	MLC_BPR_REG(_buf_, _trs_, w[2]); \
	MLC_BPR_REG(_buf_, _trs_, w[3]);

void // ipc_bitmap pertains to Initiator and Responder Mailboxes(TxTRS RxTRS)
BCMPAGEABLEFN(mlc_ipc_regs_dump)(mlc_ipc_t * ipc, struct bcmstrbuf * b, uint32 ipc_bitmap)
{
	uint32          i;
	mlc_dev_t     * dev     = MLC_DEV(ipc);
	mlc_regs_t    * regs    = dev->regs;

	MLC_BPRINT(b, MLC_FMT "regs %p size %u offset 0x%04x ipc_bitmap %04x\n",
		MLC_VAL(dev, MLC_IPC), &regs->ipc, (uint32)sizeof(regs->ipc),
		(uint32)OFFSETOF(mlc_regs_t, ipc), (uint16)ipc_bitmap);

	for (i = 0; i < dev->max_unit - 1; ++i) {
		MLC_BPR_REG(b, ipc, trs_ctrl[i]);
	}

	MLC_BPR_REG(b, ipc, status);
	MLC_BPR_REG(b, ipc, oe_wdog_control);
	MLC_BPR_REG(b, ipc, oe_wdog_count);
	MLC_BPR_REG(b, ipc, oe_wdog_lwm);
	MLC_BPR_REG(b, ipc, oe_wdog_timer);

	for (i = 0; i < dev->max_unit; ++i) {
		MLC_BPR_REG(b, ipc, ap_oobp[i].addr_lo);
		MLC_BPR_REG(b, ipc, ap_oobp[i].addr_hi);
	}
	for (i = 0; i < MLC_MBOX_MAX; ++i)
	{
		if (isclr(&ipc_bitmap, i)) continue;

		MLC_BPRINT(b,
			"  IPCTRS [i=%u] size %u offset 0x%04x ipc_bitmap 0x%04x\n",
			i, (uint32)sizeof(mlc_mbox_regs_t),
			(uint32)OFFSETOF(mlc_regs_t, ipc.mbox[i]), (1 << i));
		MLC_BPR_REG_TRS(b, ipc.mbox[i].tx);
		MLC_BPR_REG_TRS(b, ipc.mbox[i].rx);
	} // iterate MLC_MBOX_MAX

	// Dump IPC memory
	mlc_ipc_axi_slave_dump(ipc, b, ipc_bitmap);
} // mlc_ipc_regs_dump

/* Read 4Bytes IPCMEM */
static uint32
mlc_ipc_mem_read(mlc_ipc_t * ipc, uint8 trs_id, uint32 idx)
{
	mlc_dev_t *dev;
	uint32 sys_mem;
	uintptr axi_mem_addr;
	pcie_bar_window_saved_t saved UNUSED_VAR = { 0 };

	MLC_ASSERT(ipc != NULL);

	dev = MLC_DEV(ipc);
	BCM_REFERENCE(dev);

#if !defined(DONGLEBUILD)
	if (BUSTYPE(dev->sih->bustype) == PCI_BUS) {
		/* Config to IPC memory */
		axi_mem_addr = (uintptr)pcie_bar_window_switch(dev->osh,
			PCIE_BAR(0), PCIE_BAR_WINDOW(4),
			MLC_AXI_BASE_ADDR(dev->osh, dev->corerev, dev->chip_id) +
				MLC_AXI_IPCMEM_OFFSET,
			PCIE_BAR_ATTR_NONE, &saved);
	} else
#endif
	{
		MLC_ASSERT(ipc->mlc_axi_slave_addr != NULL);
		axi_mem_addr = (uintptr)(ipc->mlc_axi_slave_addr + MLC_AXI_IPCMEM_OFFSET);
	}

	// shift to the right axi addr.
	axi_mem_addr += sizeof(mlc_mbox_mem_t) * trs_id;
	axi_mem_addr += sizeof(uint32) * idx;

	MLC_RD_MEM32(MLC_IPC, uint32, axi_mem_addr, &sys_mem);

#if !defined(DONGLEBUILD)
	if (BUSTYPE(dev->sih->bustype) == PCI_BUS) {
		pcie_bar_window_restore(dev->osh, &saved);
	}
#endif

	return sys_mem;
}

static void
_mlc_halt_and_dump(mlc_dev_t *dev)
{
	wlc_macdbg_dump_misc(dev->wlc, FALSE, NULL);
	WL_ASSERT(0, dev->osh);
	(void)wlc_check_assert_type(dev->wlc, WL_REINIT_RC_MLC_TIMEOUT);
}

static void
mlc_ipc_reset(mlc_ipc_t *ipc, mlc_ipc_trans_t *initiator, mlc_regs_t *regs)
{
	uint32 idx, v32, ipctrs_en_shift;

	// Two trs packed into single trs_ctrl register
	idx = initiator->trs_id / 2;
	ipctrs_en_shift  = MLC_IPC_TRS_CTRL_IPCTRS_EN_SHIFT;
	ipctrs_en_shift += ((initiator->trs_id % 2) == 0) ?
		MLC_IPC_TRS_CTRL_EVEN_SHIFT : MLC_IPC_TRS_CTRL_ODD_SHIFT;

	// Toggle TRS enable bit
	v32 = MLC_RD_REG_NAME(MLC_IPC, regs, ipc, trs_ctrl[idx]);
	MLC_WR_REG_NAME(MLC_IPC, regs, ipc, trs_ctrl[idx], 0);

	// Clear TRS enable bit
	v32 = v32 & ~(0x1 << ipctrs_en_shift);
	MLC_WR_REG_NAME(MLC_IPC, regs, ipc, trs_ctrl[idx], v32);
	MLC_RD_REG_NAME(MLC_IPC, regs, ipc, trs_ctrl[idx]);

	// Set TRS enable bit
	v32 = v32 | (0x1 << ipctrs_en_shift);
	MLC_WR_REG_NAME(MLC_IPC, regs, ipc, trs_ctrl[idx], v32);
	MLC_RD_REG_NAME(MLC_IPC, regs, ipc, trs_ctrl[idx]);

	MLC_STATS_EXPR(initiator->war.reset_cnt++);
}

/*
 * +--------------------------------------------------------------------------+
 *  IPC device driver helper routines
 * +--------------------------------------------------------------------------+
 */

static int // Drop callback handler attached as default to all services
_mlc_sync_svc_drop(uint8 rqst_unit, mlc_sync_svc_t svc_idx,
                   void * svc_cbdata, mlc_sync_msg_t *sync_msg)
{
	mlc_ipc_t    *  ipc     = (mlc_ipc_t*)svc_cbdata;
	BCM_REFERENCE(ipc);
	MLC_ERROR((MLC_FMT "ERROR: %u::%s dropping msg[0x%08x 0x%08x 0x%08x]\n",
		MLC_IPC_VAL, rqst_unit, mlc_sync_svc_name(svc_idx),
		sync_msg->rqst[0], sync_msg->rqst[1], sync_msg->rqst[0]));
	MLC_STATS_EXPR(MLC_ERROR(("\tERROR exec %u fail %u\n",
		ipc->svc[svc_idx].stats.exec_cnt, ipc->svc[svc_idx].stats.fail_cnt)));
	return BCME_ERROR;
} // _mlc_sync_svc_drop

static INLINE void // Push the constructed initiator request into MLC's ipc mbox
__mlc_initiator_push(mlc_ipc_t * ipc, mlc_ipc_trans_t * initiator, mlc_regs_t * regs, bool retry)
{
	int32           idx;
	uint8           trs_id      = initiator->trs_id;
	mlc_ipc_trs_t * trs_rqst    = &initiator->trs_rqst;
	uint32          ipc_trs_status, _shift, _mask, loop_cnt;
#if defined(MLC_IPC_INIHIST)
	mlc_ipc_trs_t * trs_hist = NULL;
#endif /* MLC_IPC_INIHIST */
	bool            reset = FALSE;

	btrace(ipc->dev->osh, BTRACE_EVT_CAT_MLO_MLC, BTRACE_EVT_TYPE_MLC_PUSH_START, trs_id);

again:
	// Debug: RTL team request to check the IPC status before push
	_shift = (initiator->trs_id * MLC_IPC_STATUS_IPCTRS1STATUS_SHIFT);
	_mask = (0x1f << _shift);
	loop_cnt = 0;
	do {
		ipc_trs_status = ((MLC_RD_REG(&regs->ipc.status) & _mask) >> _shift);
		// fsm state bit4~1 = 1, cmd status bit0 = 0
		if (ipc_trs_status == 0x2)
			break;
		OSL_DELAY(1);
		loop_cnt++;
	}
	while (loop_cnt < MLC_SYNC_LOOP);
	if (loop_cnt == MLC_SYNC_LOOP) {
		MLC_PRINT("%s: Previous TRS[%d] req is not finish, ipc.status 0x%x\n",
			__FUNCTION__, initiator->trs_id, MLC_RD_REG(&regs->ipc.status));
		if (reset == FALSE) {
			reset = TRUE;
			mlc_ipc_reset(ipc, initiator, regs);
			goto again;
		}

		_mlc_halt_and_dump(ipc->dev);
	}

	/* Increase retry count */
	if (retry) {
		if (trs_rqst->retry < MLC_IPC_RTY_CNT_MAX)
			trs_rqst->retry++;
	} else {
		trs_rqst->retry = 0;
	}

#if defined(MLC_IPC_INIHIST)
	if (initiator->hist.base) {
		trs_hist = initiator->hist.base + initiator->hist.idx;
	}
#endif /* MLC_IPC_INIHIST */
	for (idx = MLC_IPC_TRS_WORDS - 1; idx >= 0; --idx) {
		MLC_WR_REG_NAME(MLC_IPC, regs, ipc,
		                mbox[trs_id].tx.w[idx], trs_rqst->u32[idx]);
#if defined(MLC_IPC_INIHIST)
		if (trs_hist) {
			trs_hist->u32[idx] = trs_rqst->u32[idx];
		}
#endif /* MLC_IPC_INIHIST */
	}
#if defined(MLC_IPC_INIHIST)
	if (initiator->hist.base) {
		initiator->hist.idx = (initiator->hist.idx + 1) % initiator->hist.depth;
	}
#endif /* MLC_IPC_INIHIST */
	MLC_STATS_EXPR(initiator->stats.rqst_cnt++); // issues request
	setbit(&initiator->flag, IPC_FLAG_PEND_RESP);

	btrace(ipc->dev->osh, BTRACE_EVT_CAT_MLO_MLC, BTRACE_EVT_TYPE_MLC_PUSH_END,
		(loop_cnt < MLC_SYNC_LOOP) | (trs_rqst->retry << 8));
} // __mlc_initiator_push

static INLINE void // Push the constructed initiator request into MLC's ipc mbox
__mlc_initiator_push_grp(mlc_ipc_trans_t * initiator)
{
	int32               idx;
	mlc_ipc_trs_t     * trs_rqst = &initiator->trs_rqst;
	mlc_ipc_trs_grp_t * grp_rqst = &initiator->grp_rqst;

#if defined(MLC_IPC_INIHIST)
	mlc_ipc_trs_t * trs_hist = NULL;
#endif /* MLC_IPC_INIHIST */

	trs_rqst->retry = 0;

#if defined(MLC_IPC_INIHIST)
	if (initiator->hist.base) {
		trs_hist = initiator->hist.base + initiator->hist.idx;
	}
#endif /* MLC_IPC_INIHIST */

	MLC_ASSERT(grp_rqst->trs_bytes <= MLC_IPC_GRP_SIZE_MAX);

	if (grp_rqst->trs_bytes > MLC_IPC_GRP_SIZE_MAX) {
		OSL_SYS_HALT();
	}

	for (idx = MLC_IPC_TRS_WORDS - 1; idx >= 0; --idx) {
		grp_rqst->trs_cur->u32[idx] = trs_rqst->u32[idx];
#if defined(MLC_IPC_INIHIST)
		if (trs_hist) {
			trs_hist->u32[idx] = trs_rqst->u32[idx];
		}
#endif /* MLC_IPC_INIHIST */
	}
	grp_rqst->trs_cur++;
	grp_rqst->trs_bytes += MLC_IPC_TRS_BYTES;

#if defined(MLC_IPC_INIHIST)
	if (initiator->hist.base) {
		initiator->hist.idx = (initiator->hist.idx + 1) % initiator->hist.depth;
	}
#endif /* MLC_IPC_INIHIST */

	MLC_STATS_EXPR(initiator->stats.rqst_cnt++); // issues request
} // __mlc_initiator_push_grp

static INLINE void // Audit sanity of response received by initiator
__mlc_initiator_sane(mlc_ipc_trans_t * initiator, bool is_access)
{
	mlc_ipc_trs_t * trs_rqst    = &initiator->trs_rqst;
	mlc_ipc_trs_t * trs_resp    = &initiator->trs_resp;
	BCM_REFERENCE(trs_rqst);
	BCM_REFERENCE(trs_resp);

	MLC_ASSERT(trs_resp->cmd   == trs_rqst->cmd);
	MLC_ASSERT(trs_resp->seq   == trs_rqst->seq);
	MLC_ASSERT(trs_resp->sa    == trs_rqst->da);
	MLC_ASSERT(trs_resp->da    == trs_rqst->sa);
	MLC_ASSERT(trs_resp->id    == trs_rqst->id);
	MLC_ASSERT(trs_resp->id    == initiator->trs_id);
	MLC_ASSERT(trs_resp->flags &  mlc_ipc_trs_form_response_e);

	if (!is_access)
		return; // below sanity not applicable for mlc_sync() API

	// In mlc_access: following fields are expected in a response
	MLC_ASSERT(trs_resp->intv  == 0); // INTV value 0 reserved for mlc_access
	// In mlc_access: no mlc_ipc_trs_cpu_interrupt_e
	MLC_ASSERT(trs_resp->word3 == trs_rqst->word3); // word3 returned, opaquely
} // __mlc_initiator_sane

static INLINE void // Pull the response from MLC's ipc mbox into the initiator
__mlc_initiator_pull(mlc_ipc_t * ipc, mlc_ipc_trans_t * initiator, mlc_regs_t * regs)
{
	int32           idx;
	uint8           trs_id      = initiator->trs_id;
	mlc_ipc_trs_t * trs_resp    = &initiator->trs_resp;

	// cmd_word has already been read
	for (idx = MLC_IPC_TRS_WORDS - 1; idx > 0; --idx) {
		if (isset(&initiator->flag, IPC_FLAG_READ_MEM))
			trs_resp->u32[idx] = mlc_ipc_mem_read(ipc,
				trs_id, (uint32)(MLC_TRS_U32_MAX + idx));
		else
			trs_resp->u32[idx] = MLC_RD_REG_NAME(MLC_IPC,
				regs, ipc, mbox[trs_id].rx.w[idx]);
	}

} // __mlc_initiator_pull

static bool _mlc_sync_remote_pending(mlc_ipc_t *ipc, mlc_ipc_trans_t *initiator,
	mlc_regs_t * regs);
static void mlc_sync_map_deny_aap_rqst(mlc_ipc_t *ipc, mlc_ipc_trans_t *initiator,
	mlc_regs_t * regs);

static INLINE int // Busy loop sync wait until response seq matches request seq
__mlc_initiator_sync(mlc_ipc_t * ipc, mlc_ipc_trans_t * initiator, mlc_regs_t * regs,
                     uint32 busy_loop)
{
	uint8           trs_id      =  initiator->trs_id;
	mlc_ipc_trs_t * trs_rqst    = &initiator->trs_rqst;
	mlc_ipc_trs_t * trs_resp    = &initiator->trs_resp;
	uint32          loop_cnt    = 0U;

	btrace(ipc->dev->osh, BTRACE_EVT_CAT_MLO_MLC, BTRACE_EVT_TYPE_MLC_SYNC_START, trs_id);

	do
	{
		// RD REG without logging
		trs_resp->u32[0]        = MLC_RD_REG(&regs->ipc.mbox[trs_id].rx.w[0]);
		if ((trs_resp->cmd == trs_rqst->cmd) &&
			(trs_resp->seq == trs_rqst->seq) &&
			(trs_resp->retry == trs_rqst->retry)) {
			break; // received response with matching seq and retry number
		}

		/* Check if PSMWD is waiting for process and the assert_type is set to stop wl */
		if (ipc->dev->lmac_wd_chk.cb != NULL &&
		    ipc->dev->lmac_wd_chk.cb(ipc->dev->lmac_wd_chk.ctx, FALSE)) {
			MLC_ERROR((MLC_FMT "PSMWD detected during MLC sync\n", MLC_IPC_VAL));
			clrbit(&initiator->flag, IPC_FLAG_READ_MEM);
			clrbit(&initiator->flag, IPC_FLAG_PEND_RESP);
			return BCME_NOTREADY;
		}

		/* Avoid continuous polling after some time, start increasing timeout gradually */
#if defined(BCMQT) && !defined(DONGLEBUILD)
		OSL_SLEEP(1 + ((loop_cnt / 1000) * 10));
#else
		OSL_DELAY(1 + ((loop_cnt / 1000) * 10));
#endif
		loop_cnt += (1 + ((loop_cnt / 1000) * 10));

		/* MAP only, detect deadlock in the polling */
		if ((ipc->dev->mlo_unit == MLC_UNIT_MAP) &&
			_mlc_sync_remote_pending(ipc, initiator, regs)) {
			mlc_sync_map_deny_aap_rqst(ipc, initiator, regs);
		}
	}
	while (loop_cnt < busy_loop);

#ifdef BCMQT
	MLC_PRINT("%s: %s at %d polling\n", __FUNCTION__,
		(loop_cnt < busy_loop) ? "Got response" : "Timeout",
		loop_cnt);
#endif

	// Clear IPC_FLAG_READ_MEM flag
	clrbit(&initiator->flag, IPC_FLAG_READ_MEM);

	/* Timeout.  Double check the IPCMEM */
	if (loop_cnt >= busy_loop) {
		mlc_ipc_trs_t trs_resp_mem;

		trs_resp_mem.u32[0] = mlc_ipc_mem_read(ipc, trs_id, MLC_TRS_U32_MAX);
		if ((trs_resp_mem.cmd == trs_rqst->cmd) && (trs_resp_mem.seq == trs_rqst->seq)) {
			MLC_ERROR((MLC_FMT "REG [0x%x] MEM [0x%x]\n", MLC_IPC_VAL,
				trs_resp->u32[0], trs_resp_mem.u32[0]));
			/* WAR: IPCMEM value is not fetched to REG */
			setbit(&initiator->flag, IPC_FLAG_READ_MEM);
			trs_resp->u32[0] = trs_resp_mem.u32[0];
			loop_cnt = busy_loop - 1;
			MLC_STATS_EXPR(initiator->war.ipcmem_cnt++);
		}
	}

	/*
	 * The final HW design MAP(initiator) ACCESS_RD_DMA AAP has two phases
	 * 1. Initiator MAP send trs ACCESS_RD_DMA request to AAP
	 * 2. AAP generate Response trs and DMA src(trs:word2) to dest(MAP's MLC mem pool)
	 * 3. MAP MLC DMA src(MLC mem pool) to dest(ap_oobp[resp trs:sa])
	 */
	/* Above polling trs_resp->seq will be success when MAP receive response
	 * at step 2 but the step 3 is not finish.
	 * Add following ipc_trs_status polling check to wait step 3 done.
	 */
	if ((loop_cnt < busy_loop) &&
		(trs_rqst->cmd == mlc_ipc_trs_access_rd_dma_e ||
		trs_rqst->cmd == mlc_ipc_trs_access_rd_tbl_e)) {

		uint32 ipc_trs_status, _shift, _mask;

		_shift = (initiator->trs_id * MLC_IPC_STATUS_IPCTRS1STATUS_SHIFT);
		_mask = (0x1f << _shift);
		loop_cnt = 0;
		do
		{
			ipc_trs_status = ((MLC_RD_REG(&regs->ipc.status) & _mask) >>
				_shift);
			ipc_trs_status = ipc_trs_status >> 1; // Get fsm state
			if (ipc_trs_status == 1) // Step 3 done
				break;
			OSL_DELAY(1);
			loop_cnt++;
		}
		while (loop_cnt < busy_loop);

#ifdef BCMQT
		MLC_PRINT("%s: DMA %s at %d polling (DMA)\n", __FUNCTION__,
			(loop_cnt < busy_loop) ? "Done" : "Timeout",
			loop_cnt);
#endif
		if (loop_cnt >= busy_loop) {
			MLC_PRINT("%s: DMA read not finish, ipc.status 0x%x\n",
				__FUNCTION__, MLC_RD_REG(&regs->ipc.status));
			// The mlc_ipc_reset will be called in next retry.
		}
	}

	MLC_STATS_EXPR({
		if (loop_cnt > initiator->stats.loop_hwm)
			initiator->stats.loop_hwm = loop_cnt;
	})

	clrbit(&initiator->flag, IPC_FLAG_PEND_RESP);

	btrace(ipc->dev->osh, BTRACE_EVT_CAT_MLO_MLC, BTRACE_EVT_TYPE_MLC_SYNC_END,
		loop_cnt < busy_loop);

	if (loop_cnt < busy_loop) {
		MLC_STATS_EXPR(initiator->stats.resp_cnt++); // receives response
		return BCME_OK;
	} else {
		MLC_STATS_EXPR(initiator->stats.fail_cnt++); // receives response
		return BCME_ERROR; // Undefined behavior
	}

} // __mlc_initiator_sync

static INLINE void // Pull the request from MLC's ipc mbox into the responder
__mlc_responder_pull(mlc_ipc_trans_t * responder, mlc_regs_t * regs)
{
	int32           idx;
	uint8           trs_id      = responder->trs_id;
	mlc_ipc_trs_t * trs_rqst    = &responder->trs_rqst;

	/* Read rx.w[0] first to prevent a corner case that the w[0] is new
	 * request but the w[1]~[3] are old request.
	 */
	for (idx = 0; idx < MLC_IPC_TRS_WORDS; idx++) {
		trs_rqst->u32[idx] = MLC_RD_REG_NAME(MLC_IPC, regs, ipc,
		                                     mbox[trs_id].rx.w[idx]);
	}

	MLC_STATS_EXPR(responder->stats.rqst_cnt++); // receives request

} // __mlc_responder_pull

static INLINE bool // Audit sanity of a Request received by a responder
__mlc_responder_sane(mlc_ipc_trans_t * responder)
{
	mlc_ipc_trs_t     * trs_rqst     = &responder->trs_rqst;

	MLC_ASSERT(trs_rqst->id == responder->trs_id);

	/* Handle a corner case that the mlc_access TRS message overrode the last retry
	 * mlc_sync TRS message.  In the meantime the responder TRS interrupt bit is still
	 * set for last retry mlc_sync TRS message.
	 * In this case, the responder CPU will handle a mlc_access TRS message mistakenly.
	 * The solution is to ignore this out-of-order MLC HW signal, so the next try from
	 * initiator will correct the sequence.
	 */
	if ((trs_rqst->cmd < mlc_ipc_trs_cmd_software_e) ||
		(trs_rqst->cmd >= (mlc_ipc_trs_cmd_software_e + MLC_SYNC_SVC_MAX))) {
		return FALSE;
	}

	MLC_ASSERT(trs_rqst->intv < mlc_sync_mode_max_e);

	return TRUE;
} // __mlc_responder_sane

static INLINE void // Push the response from responder into MLC's ipc mbox
__mlc_responder_push(mlc_ipc_t * ipc, mlc_ipc_trans_t * responder, mlc_regs_t * regs,
                     uint32 need_response)
{
	uint8               trs_id      = responder->trs_id;
	mlc_ipc_trs_t     * trs_resp    = &responder->trs_resp;		/**< resp message */
	uint32              rqst_cmd_word;

	/* Drop the pending response if peer HW MLC Access request is here. */
	rqst_cmd_word = MLC_RD_REG_NAME(MLC_IPC, regs, ipc, mbox[trs_id].rx.w[0]);
	rqst_cmd_word = BCM_GBF(rqst_cmd_word, MLC_IPC_TRS_CMD);
	if (rqst_cmd_word < mlc_ipc_trs_cmd_software_e) {
		MLC_ERROR((MLC_FMT
			"Peer MLC Access Rqst is here, drop pending Sync Resp "
			"%s rqst_cmd_word[0x%08x] resp[0x%08x 0x%08x 0x%08x 0x%08x]\n", MLC_IPC_VAL,
			mlc_ap_name(responder->peer_unit), rqst_cmd_word,
			trs_resp->u32[0], trs_resp->u32[1], trs_resp->u32[2], trs_resp->u32[3]));
		MLC_STATS_EXPR(responder->war.drop_presp_cnt++);
		goto done;
	}

	if (need_response) {
		int32  idx;
		for (idx = MLC_IPC_TRS_WORDS - 1; idx > 0; --idx) {
			MLC_WR_REG_NAME(MLC_IPC, regs, ipc, mbox[trs_id].tx.w[idx],
			                trs_resp->u32[idx]);
		}
	}
	MLC_WR_REG_NAME(MLC_IPC, regs, ipc, mbox[trs_id].tx.w[0], trs_resp->u32[0]);
	MLC_STATS_EXPR(responder->stats.resp_cnt++); // issues response

done:
	clrbit(&responder->flag, IPC_FLAG_PEND_RESP);

	responder->rty.prev_seq = trs_resp->seq;
} // __mlc_responder_push

/*
 * +--------------------------------------------------------------------------+
 *  IPC Service Queue Helper
 * +--------------------------------------------------------------------------+
 */
static const size_t
BCMATTACHDATA(_mlc_ipc_svc_queue_depth)[MLC_SYNC_SVC_QUEUE_MAX] =
{ MLC_SYNC_SVC_QUEUE_DPC, MLC_SYNC_SVC_QUEUE_EVT };

static void
mlc_ipc_svc_queue_init(mlc_dev_t * dev, mlc_ipc_t * ipc)
{
	int                     idx;
	uint32                  mem_size;
	mlc_ipc_svc_queue_t   * svc_queue;

	for (idx = 0; idx < MLC_SYNC_SVC_QUEUE_MAX; ++idx)
	{
		svc_queue           = &ipc->svc_queue[idx];
		if (svc_queue->base != NULL) {
			bcm_ring_init(&svc_queue->ring);
			mem_size        = svc_queue->depth * sizeof(mlc_ipc_trs_svc_t);
			memset(svc_queue->base, 0, mem_size);
		}
	}
}

static void // Deallocate TRS queueing resources for deferred SVC processing
BCMATTACHFN(_mlc_ipc_svc_queue_detach)(mlc_dev_t * dev, mlc_ipc_t * ipc)
{
	int                     idx;
	uint32                  mem_size;
	mlc_ipc_svc_queue_t   * svc_queue;

	for (idx = 0; idx < MLC_SYNC_SVC_QUEUE_MAX; ++idx)
	{
		svc_queue           = &ipc->svc_queue[idx];
		if (svc_queue->base != NULL) {
			mem_size        = svc_queue->depth * sizeof(mlc_ipc_trs_svc_t);
			MFREE(dev->osh, svc_queue->base, mem_size);
			svc_queue->base = NULL;
		}
	}
} // _mlc_ipc_svc_queue_detach

static int // Allocate resources for queueing of TRS for deferred SVC processing
BCMATTACHFN(_mlc_ipc_svc_queue_attach)(mlc_dev_t * dev, mlc_ipc_t * ipc)
{
	int                     idx;
	uint32                  mem_size;
	mlc_ipc_svc_queue_t   * svc_queue;

	MLC_TRACE((MLC_FMT "ATTACH IPC SVC TRS Queue\n", MLC_IPC_VAL));

	for (idx = 0; idx < MLC_SYNC_SVC_QUEUE_MAX; ++idx)
	{
		svc_queue           = &ipc->svc_queue[idx];
		bcm_ring_init(&svc_queue->ring);
		svc_queue->depth    = _mlc_ipc_svc_queue_depth[idx];
		mem_size            = svc_queue->depth * sizeof(mlc_ipc_trs_svc_t);
		svc_queue->base     = MALLOCZ(dev->osh, mem_size);
		if (svc_queue->base == NULL) {
			MLC_ERROR((MLC_FMT "malloc %u mlc_ipc_trs_t, size %u failure\n",
				MLC_IPC_VAL, svc_queue->depth, mem_size));
			MLC_ASSERT(svc_queue->base != NULL);
			goto mlc_ipc_svc_queue_attach_fault;
		}
	}

	return BCME_OK;

mlc_ipc_svc_queue_attach_fault:
	_mlc_ipc_svc_queue_detach(dev, ipc);
	return BCME_NOMEM;
} // _mlc_ipc_svc_queue_attach

static INLINE int // Put the responder's request into appropriate service queue
__mlc_ipc_svc_queue_put(mlc_ipc_t * ipc, mlc_ipc_trans_t * responder)
{
	int                     elem_idx, queue_idx;
	mlc_ipc_svc_queue_t   * svc_queue;
	mlc_ipc_trs_t         * trs_rqst;
	mlc_ipc_trs_svc_t     * svc_elem;

	trs_rqst                = &responder->trs_rqst;
	queue_idx               = trs_rqst->intv - mlc_sync_mode_dpc_e;
	MLC_ASSERT(queue_idx < MLC_SYNC_SVC_QUEUE_MAX);
	svc_queue               = &ipc->svc_queue[queue_idx];

	elem_idx                = bcm_ring_prod(&svc_queue->ring, svc_queue->depth);
	if (elem_idx == BCM_RING_FULL)
		return BCME_NORESOURCE;
	svc_elem                = svc_queue->base + elem_idx;
	svc_elem->trs_rqst      = *trs_rqst; // copy as is entire 4 word TRS
	svc_elem->ignore        = 0;
#if defined(MLC_IPC_RSP_RTT)
	svc_elem->put_time      = (time_us_t)OSL_SYSUPTIME_US();
#endif

	MLC_STATS_EXPR(svc_queue->stats.enqueue_cnt++); // enqueue a svc request
	return BCME_OK;
} // __mlc_ipc_svc_queue_put

static INLINE mlc_ipc_trans_t *
__mlc_ipc_svc_queue_get(mlc_ipc_t * ipc, int *cur_elem_idx, int *cur_queue_idx)
{
	int                     elem_idx, queue_idx;
	mlc_ipc_svc_queue_t   * svc_queue;
	mlc_ipc_trs_svc_t     * svc_elem;
	mlc_ipc_trs_t         * trs_rqst;
	mlc_ipc_trans_t       * responder;
#if defined(MLC_IPC_RSP_RTT)
	uint32                  rtt_delta;
#endif

	for (queue_idx = 0; queue_idx < MLC_SYNC_SVC_QUEUE_MAX; ++queue_idx)
	{
		svc_queue           = &ipc->svc_queue[queue_idx];
		do {
			elem_idx            = bcm_ring_cons(&svc_queue->ring, svc_queue->depth);
			if (elem_idx == BCM_RING_EMPTY) break;
			svc_elem            = svc_queue->base + elem_idx;
			if (!svc_elem->ignore) break;
		} while (1);

		if (elem_idx == BCM_RING_EMPTY) continue;

		responder           = ipc->trans[svc_elem->trs_rqst.id];
		trs_rqst            = &responder->trs_rqst;
		*trs_rqst           = svc_elem->trs_rqst; // copy as is entire 4 word TRS
#if defined(MLC_IPC_RSP_RTT)
		svc_elem->get_time  = (time_us_t)OSL_SYSUPTIME_US();
		*cur_elem_idx       = elem_idx;
		*cur_queue_idx      = queue_idx;
		rtt_delta           = svc_elem->get_time - svc_elem->put_time;
		if (rtt_delta > svc_queue->rtt_get.hwm) {
			svc_queue->rtt_get.hwm   = rtt_delta;
			svc_queue->rtt_get.word0 = svc_elem->trs_rqst.word0;
			svc_queue->rtt_get.word1 = svc_elem->trs_rqst.word1;
		}
#endif /* MLC_IPC_RSP_RTT */

		MLC_STATS_EXPR(svc_queue->stats.dequeue_cnt++); // dequeue a svc request
		return responder;
	}

	return NULL;
} // __mlc_ipc_svc_queue_get

static void
__mlc_ipc_svc_queue_elem_set_ignore(mlc_ipc_t * ipc, int8 trs_id, uint8 seq)
{
	int                     read_idx, queue_idx, elem_idx, write_idx;
	mlc_ipc_svc_queue_t   * svc_queue;
	mlc_ipc_trs_svc_t     * svc_elem;

	for (queue_idx = 0; queue_idx < MLC_SYNC_SVC_QUEUE_MAX; ++queue_idx)
	{
		svc_queue  = &ipc->svc_queue[queue_idx];
		read_idx   = svc_queue->ring.read;
		write_idx  = svc_queue->ring.write;
		if (read_idx == write_idx) continue;
		elem_idx = read_idx;
		do {
			svc_elem            = svc_queue->base + elem_idx;
			if (svc_elem->trs_rqst.id == trs_id &&
				svc_elem->trs_rqst.seq == seq) {
				svc_elem->ignore = 1;
				return;
			}
			elem_idx = (elem_idx + 1) % svc_queue->depth;
		} while (elem_idx != write_idx);
	}
}

#if defined(MLC_IPC_RSP_RTT)
static INLINE void
__mlc_ipc_svc_queue_exe_done(mlc_ipc_t * ipc, int elem_idx, int queue_idx)
{
	mlc_ipc_svc_queue_t   * svc_queue;
	mlc_ipc_trs_svc_t     * svc_elem;
	uint32                  rtt_delta;

	MLC_ASSERT(queue_idx < MLC_SYNC_SVC_QUEUE_MAX);
	svc_queue = &ipc->svc_queue[queue_idx];

	MLC_ASSERT(elem_idx < svc_queue->depth);
	svc_elem  = svc_queue->base + elem_idx;
	svc_elem->exe_time = (time_us_t)OSL_SYSUPTIME_US();
	rtt_delta = svc_elem->exe_time - svc_elem->get_time;
	if (rtt_delta > svc_queue->rtt_exe.hwm) {
		svc_queue->rtt_exe.hwm = rtt_delta;
		svc_queue->rtt_exe.word0 = svc_elem->trs_rqst.word0;
		svc_queue->rtt_exe.word1 = svc_elem->trs_rqst.word1;
	}
} // __mlc_ipc_svc_queue_exe_done
#endif /* MLC_IPC_RSP_RTT */

/*
 * +--------------------------------------------------------------------------+
 * IPC device driver ISR / Worklet Handlers
 * +--------------------------------------------------------------------------+
 *  On a MLC interrupt (mlc_regs::top::core::intstatus), bit#31 signals a second
 *  level MLC IPC ISR handler (See MLC_TOP_CORE_INTSTATUS_IPC_INT_(SHIFT/MASK).
 *
 *  mlc_regs::top::oe::intstatus carries the intstatus for the various TRS.
 *  In mlc_defs.h, mlc_ipc_int_t describes the layout of this 32b oe::intstatus.
 *
 *  Aside from the wdog and halt interrupts, only the responder TRS are enabled.
 *  0th bit in each of the three trs_intv[] bytes correspond to the mlc_access
 *  related REQUEST commands. These commands are directly handled by the MLC
 *  Core and RESPONSES sent back. The option to enable the CPU is present, but
 *  not useful, as by the time the SW ISR runs and can peek into the TRS, HW
 *  could have completed the REQUEST and is now handling a new REQUEST on the
 *  same TRS. The remaining bits in trs_intv[] correspond to mlc_sync_mode
 *  values that would be placed into the REQUEST's command word 3bit INTV.
 *  Presently 3 sync_modes are defined, an ISR, a DPC and an EVT. The latter two
 *  modes pertain to worklet invocation as deferred work, with DPC and EVT
 *  signifying two priorities (if needed). All DPC TRS need to be deferred by
 *  queueing the entire REQUEST and ACKNOWLEDGING the REQUEST immediately.
 *
 *  As the initiator TRS is deployed as a synchronous programmer's API, the
 *  interrupt for a RESPONSE arrival at an initiator is not enabled. TRS IDs
 *  with even numbers [0, 2, 4] are initiators and number [1, 3, 5] correspond
 *  to responders. Only responder interrupts are enabled in the 6bit trs_id_map.
 *
 *  Responder TRS processing algorithm, given a oe::intstatus. Iterate through
 *  oe::intstatus::trs_id_map invoking the responder's process routine.
 *  A Responder queries its trs_inv and decodes the sync_mode. If the sync_mode
 *  is ISR mode, then the service callback is invoked. If DPC or EVT, then the
 *  TRS is queued for DPC processing.
 *
 * +--------------------------------------------------------------------------+
 */

static void // Service Queue handler in DPC contexts
mlc_ipc_handler_process(mlc_ipc_t * ipc)
{
	uint8               rqst_unit;
	mlc_sync_svc_t      svc_idx;
	mlc_sync_msg_t      sync_msg;
	mlc_ipc_svc_t     * sync_svc;
	mlc_ipc_trs_t     * trs_rqst;
	mlc_ipc_trs_t     * trs_resp;
	mlc_ipc_trans_t   * responder;
	int                 elem_idx, queue_idx;

	ASSERT_NOT_ISR(ipc->dev->osh);

	while ((responder   = __mlc_ipc_svc_queue_get(ipc, &elem_idx, &queue_idx)) != NULL)
	{
		rqst_unit           = responder->peer_unit;
		trs_rqst            = &responder->trs_rqst;
		trs_resp            = &responder->trs_resp;
		svc_idx             = trs_rqst->cmd - mlc_ipc_trs_cmd_software_e;
		sync_svc            = &ipc->svc[svc_idx];

		sync_msg.rqst[0]    = trs_rqst->word1;
		sync_msg.rqst[1]    = trs_rqst->word2;
		sync_msg.rqst[2]    = trs_rqst->word3;

		/* cbfunc() calls eg wlc_mlc_sync_svc_cb() */
		sync_svc->cbfunc(rqst_unit, svc_idx, sync_svc->cbdata, &sync_msg);

#if defined(MLC_IPC_RSP_RTT)
		__mlc_ipc_svc_queue_exe_done(ipc, elem_idx, queue_idx);
#else
		BCM_REFERENCE(elem_idx);
		BCM_REFERENCE(queue_idx);
#endif

		/* Send response for deferred processing */
		if (isset(&responder->flag, IPC_FLAG_PEND_RESP)) {
			trs_resp->word1 = sync_msg.resp[0];
			trs_resp->word2 = sync_msg.resp[1];
			trs_resp->word3 = sync_msg.resp[2];

			__mlc_responder_push(ipc, responder, ipc->dev->regs,
				trs_rqst->flags & mlc_ipc_trs_need_response_e);
		}
	}
} // mlc_ipc_handler_process

static INLINE void // Handle an awaiting request
__mlc_ipc_isr_respond(mlc_ipc_t * ipc, mlc_ipc_trans_t * responder, mlc_regs_t * regs)
{
	int                 bcme;
	uint8               rqst_unit;
	uint32              flags, need_response;
	mlc_sync_svc_t      svc_idx;
	mlc_ipc_svc_t     * sync_svc;
	mlc_ipc_trs_t     * trs_rqst;
	mlc_ipc_trs_t     * trs_resp;
	bool                push_response;

	MLC_ASSERT(responder != NULL);

	trs_rqst                = &responder->trs_rqst;
	trs_resp                = &responder->trs_resp;
	rqst_unit               = responder->peer_unit;
	svc_idx                 = trs_rqst->cmd - mlc_ipc_trs_cmd_software_e;
	sync_svc                = &ipc->svc[svc_idx];
	need_response           = trs_rqst->flags & mlc_ipc_trs_need_response_e;
	push_response           = FALSE;

	// mlc_sync invoked by initiator on peer allways polls for response, and
	// would have NOT enabled the initiators RxTRS ID interrupt.
	// Nevertheless, response always sent with cpu interrupt flagged
	flags                   = mlc_ipc_trs_form_response_e
		                    | mlc_ipc_trs_cpu_interrupt_e;

	MLC_TRACE((MLC_FMT "respond TRS %u SVC %s [0x%08x 0x%08x 0x%08x 0x%08x]\n",
		MLC_IPC_VAL, responder->trs_id, mlc_sync_svc_name(svc_idx),
		trs_rqst->word0, trs_rqst->word1, trs_rqst->word2, trs_rqst->word3));

	if (responder->rty.prev_seq == trs_rqst->seq) {
		/* Response with rqst's retry count */
		trs_resp->retry = trs_rqst->retry;

		responder->rty.cnt++;
		push_response = TRUE;
		goto push_resp;
	} else if (responder->rty.cnt > 0) {
		if (responder->rty.cnt > responder->rty.cnt_max) {
			responder->rty.cnt_max = responder->rty.cnt;
		}
		responder->rty.cnt_tot += responder->rty.cnt;
		responder->rty.cnt = 0;
	}

	if (trs_rqst->intv == mlc_sync_mode_isr_e)
	{
		mlc_sync_msg_t        sync_msg;

		sync_msg.rqst[0]    = trs_rqst->word1;
		sync_msg.rqst[1]    = trs_rqst->word2;
		sync_msg.rqst[2]    = trs_rqst->word3;

		bcme = sync_svc->cbfunc(rqst_unit, svc_idx, sync_svc->cbdata, &sync_msg);

		if (need_response) {
			trs_resp->word1 = sync_msg.resp[0];
			trs_resp->word2 = sync_msg.resp[1];
			trs_resp->word3 = sync_msg.resp[2];
		}

		push_response = TRUE;
	} else {
		// queue request into dpc or evt service queue
		bcme = __mlc_ipc_svc_queue_put(ipc, responder);

		if (!bcme && need_response)
			setbit(&responder->flag, IPC_FLAG_PEND_RESP);
		else
			push_response = TRUE;
	}

	if (bcme) // service callback returned fail or no space to queue svc request
		flags              |= mlc_ipc_trs_fail_response_e;

	trs_resp->cmd_word      = responder->cmd_word; // sa, da, id from template
	trs_resp->cmd           = trs_rqst->cmd;
	trs_resp->seq           = trs_rqst->seq;
	trs_resp->retry         = trs_rqst->retry;
	trs_resp->intv          = trs_rqst->intv;
	trs_resp->flags         = flags;

push_resp:
	if (push_response)
		__mlc_responder_push(ipc, responder, regs, need_response);
} // __mlc_ipc_isr_respond

/* ipc_intstatus interation, invoking responder(s) on request arrival */
static void
mlc_ipc_isr_process(mlc_ipc_t * ipc, uint32 ipc_intstatus)
{
	uint32          trs_id,  trs_id_map;
	mlc_regs_t    * regs    = ipc->dev->regs;

	ASSERT_IN_ISR(ipc->dev->osh);

	trs_id_map = BCM_GBF(ipc_intstatus, MLC_IPC_INT_TRS_ID_MAP);

	MLC_ASSERT((trs_id_map & ipc->initiator_trs_bitmap) == 0U);
	// Iterrupts status bits related to Initiators are ignored
	trs_id_map &= ipc->responder_trs_bitmap; // Extract Responders
	// Iterate through the odd number TRS IDs, i.e. Responder TRS IDs
	for (trs_id = 0; trs_id < MLC_IPC_TRS_ID_MAX; trs_id++)
	{
		if (trs_id_map & MLC_IPC_TRS_ID_MAP(trs_id))
		{
			mlc_ipc_trans_t   * responder   = ipc->trans[trs_id];
			MLC_ASSERT(responder != NULL);
			MLC_ASSERT(responder->mlo_role  == mlc_ipc_role_responder_e);
			MLC_ASSERT(responder->trs_id    == trs_id);
			MLC_ASSERT(isclr(&responder->flag, IPC_FLAG_PEND_RESP));

			__mlc_responder_pull(responder, regs);
			// Sanity of mlc_sync TRS Request
			if (__mlc_responder_sane(responder)) {
				__mlc_ipc_isr_respond(ipc, responder, regs);
			}
		}
	}
}

/**
 * ISR for processing top level MLC IPC interface update interrupt (MLC_INTSTATUS.IPC_INT).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */

static bool
mlc_isr_ipc_top(uint32 intstatus, void *cbdata)
{
	mlc_ipc_t *ipc  = (mlc_ipc_t*)cbdata;

	ASSERT(intstatus & MLC_TOP_SYS_INTMASK_IPC_MASK);

	/* Read IPC interrupt status and call any registered handlers */
	mlc_intr_process(ipc->dev->osh, MLC_INTR_IPC);

	/* Don't request handler function */
	return FALSE;
}

/**
 * ISR for processing MLC IPC responder interrupts.
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		TRUE to request scheduling of the associated handler function.
 */

static bool
mlc_isr_ipc(uint32 intstatus, void *cbdata)
{
	mlc_ipc_t *ipc  = (mlc_ipc_t*)cbdata;

	ASSERT(intstatus & INTR_INTMASK_ALL);

	mlc_ipc_isr_process(ipc, intstatus);

	/* Request handler function (@see mlc_handler_ipc) */
	return TRUE;
}

/**
 * Interrupt handler for processing MLC IPC responder interrupts.
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
mlc_handler_ipc(uint32 intstatus, void *cbdata)
{
	mlc_ipc_t* ipc = (mlc_ipc_t*)cbdata;

	/* Process pending IPC indications */
	mlc_ipc_handler_process(ipc);

	/* Don't reschedule */
	return 0;
}

/*
 * +--------------------------------------------------------------------------+
 *  IPC device driver bringup routines
 * +--------------------------------------------------------------------------+
 */

int // Configure a IPC Service entity
BCMATTACHMLOFN(mlc_sync_svc_config)(void *_dev, mlc_sync_svc_t svc_idx,
               mlc_sync_svc_cb_t svc_cbfunc, void * svc_cbdata)
{
	mlc_dev_t     * dev	= (mlc_dev_t *)_dev;
	mlc_ipc_t     * ipc     = &dev->ipc;

	MLC_AUDIT_DEV(dev);
	MLC_TRACE((MLC_FMT "Register %u. SVC_%s" MLC_CB_FMT "\n", MLC_IPC_VAL,
		svc_idx, mlc_sync_svc_name(svc_idx), (uintptr)svc_cbfunc, svc_cbdata));
	if (svc_idx >= MLC_SYNC_SVC_MAX) {
		MLC_ERROR((MLC_FMT "Bad svc_idx %u failure\n", MLC_IPC_VAL, svc_idx));
		return BCME_BADARG;
	}
	ipc->svc[svc_idx].svc_idx   = svc_idx;
	ipc->svc[svc_idx].cbfunc    = svc_cbfunc;
	ipc->svc[svc_idx].cbdata    = svc_cbdata;

	MLC_STATS_ZERO(ipc->svc[svc_idx].stats.exec_cnt);
	MLC_STATS_ZERO(ipc->svc[svc_idx].stats.fail_cnt);

	return BCME_OK;
} // mlc_sync_svc_config

int // Attach a IPC device driver for the MLC Core's IPC sub block
BCMATTACHFN(mlc_ipc_attach)(mlc_dev_t * dev, mlc_ipc_t * ipc)
{
	int     svc_idx;
	int     bcme    = BCME_OK;
	MLC_ASSERT(dev == MLC_DEV(ipc));
	ipc->dev        = dev;
	MLC_TRACE((MLC_FMT "ATTACH BGN\n", MLC_IPC_VAL));

	bcme    += _mlc_ipc_svc_queue_attach(dev, ipc);

	// Register a default drop handler to each service
	for (svc_idx  = 0; svc_idx < MLC_SYNC_SVC_MAX; ++svc_idx) {
		bcme += mlc_sync_svc_config(dev, svc_idx, _mlc_sync_svc_drop, ipc);
	}
	bcme += mlc_svc_attach(ipc); /* Attach MLC over IPC Services (hist, dump, time) */

	/* Register handler for top level MLC IPC interface update interrupt
	 * (@see mlc_isr_ipc).
	 */
	mlc_intr_register_and_enable(dev->osh, MLC_INTR_SYS,
		MLC_TOP_SYS_INTMASK_IPC_MASK, mlc_isr_ipc_top, ipc, NULL, NULL);

	/* Register handler for MLC IPC responder interrupt
	 * (@see mlc_isr_ipc, @see mlc_handler_ipc)
	 */
	mlc_intr_register_ex(dev->osh, MLC_INTR_IPC, INTR_INTMASK_ALL,
		mlc_isr_ipc, ipc, mlc_handler_ipc, ipc, SCHEDULER_PRIORITY_HIGHEST + 1,
		SCHEDULER_DEFAULT_INT_QUOTA, NULL, INTR_HANDLER_FLAG_NONE);

#if !defined(DONGLEBUILD)
	if (BUSTYPE(dev->sih->bustype) != PCI_BUS) {
		/* Map Axi slave IPC region */
		uint32 cpu_addr_pa = SI_AXI_TO_CPU_ADDR_PA(dev->sih,
			MLC_AXI_BASE_ADDR(dev->osh, dev->corerev, dev->chip_id));
		ipc->mlc_axi_slave_addr = (volatile uint8*)SI_PA_TO_VA(dev->sih, cpu_addr_pa);
	}
#else
	ipc->mlc_axi_slave_addr = (volatile uint8*)MLC_AXI_BASE_ADDR(dev->osh, dev->corerev,
		dev->chip_id);
#endif /* !DONGLEBUILD */

	MLC_TRACE((MLC_FMT "ATTACH END %s\n", MLC_IPC_VAL, bcme ? "KO" : "OK"));

	return bcme;
} // mlc_ipc_attach

void
mlc_ipc_unbind_mlo_ipc(mlc_ipc_t * ipc)
{
	mlc_dev_t	  * dev = ipc->dev;
	mlo_ipc_t	  * mlo_ipc = dev->mlo_ipc;
	mlo_ipc_ap_t      * mlo_ipc_ap  = dev->mlo_ipc_ap_self;
	int8                self_unit   = (uint32)mlo_ipc_ap->mlo_unit;
	uint32 ap_unit, peer_unit;
	uint32              mem_size;
#if defined(MLC_IPC_INIHIST)
	mlc_ipc_trans_t   * initiator;
#endif /* MLC_IPC_INIHIST */
	uint32              v32;
	uint32              trs_id;

	// Disable TRS
	for (trs_id = 0; trs_id < MLC_MBOX_MAX; ++trs_id) {
		// two trs packed into single trs_ctrl register
		uint32      idx     = trs_id / 2;

		if ((ipc->enab_bitmap & (1 << trs_id)) == 0) continue;

		MLC_WR_REG_NAME(MLC_IPC, dev->regs, ipc, trs_ctrl[idx], 0);
	}

	mlc_intr_disable(dev->osh, MLC_INTR_IPC, INTR_INTMASK_ALL);

	/* As initiator/responder bitmaps could change and initiator's RX TRS int is not enabled,
	 * we need to clear the pending masked interrupts to avoid hitting the assertion check in
	 * mlc_ipc_isr_process() once the initiator bitmap is changed after MLO role migration
	 */
	v32 = MLC_RD_REG_NAME(MLC_TOP, dev->regs, top, ipc.intstatus);
	MLC_WR_REG_NAME(MLC_TOP, dev->regs, top, ipc.intstatus, v32);

	ipc->enab_bitmap = 0;
	ipc->initiator_trs_bitmap = 0;
	ipc->responder_trs_bitmap = 0;

	for (ap_unit = 0; ap_unit < PCIE_IPC_AP_UNIT_MAX; ++ap_unit) {
		peer_unit = mlo_ipc->sys.mlo_unit[ap_unit]; // get mlo_unit assigned

		if ((peer_unit == self_unit) || (peer_unit == MLC_UNIT_INV)) {
			continue;
		}

		if (!ipc->oemem[peer_unit].va) {
			continue;
		}

		DMA_FREE_CONSISTENT(dev->osh, ipc->oemem[peer_unit].va,
			ipc->oemem[peer_unit]._alloced, ipc->oemem[peer_unit].pa, 0);
		ipc->oemem[peer_unit].va = NULL;

#if defined(MLC_IPC_INIHIST)
		initiator = &ipc->initiator[peer_unit];
		if (initiator->hist.base) {
			mem_size = MLC_IPC_INIHIST_DEPTH * sizeof(mlc_ipc_trs_t);
			MFREE(dev->osh, initiator->hist.base, mem_size);
			initiator->hist.base = NULL;
		}
#endif /* MLC_IPC_INIHIST */
	}
}

int // Attach a IPC device driver for the MLC Core's IPC sub block
BCMATTACHFN(mlc_ipc_detach)(mlc_ipc_t * ipc)
{
	mlc_dev_t	  * dev = ipc->dev;

	mlc_ipc_unbind_mlo_ipc(ipc);
	_mlc_ipc_svc_queue_detach(dev, ipc);

	return BCME_OK;
}

/*
 * +--------------------------------------------------------------------------+
 *  IPC device driver BIND self to MLO IPC
 * +--------------------------------------------------------------------------+
 */

int // Allocate resources and bind self to MLO IPC
BCMATTACHMLOFN(mlc_ipc_bind_mlo_ipc)(mlc_ipc_t * ipc, mlo_ipc_t * mlo_ipc)
{
	int8                peer_unit;
	uint32              ap_unit, mlo_unit; // iterators
	mlc_ipc_trans_t   * initiator;
	mlc_ipc_trans_t   * responder;
	void              * oemem_ptr;

	mlc_dev_t         * dev         = MLC_DEV(ipc); // ipc->dev
	mlo_ipc_ap_t      * mlo_ipc_ap  = dev->mlo_ipc_ap_self;
	int8                self_unit   = (uint32)mlo_ipc_ap->mlo_unit;
	int                 bcme        = BCME_OK;
#if defined(MLC_IPC_INIHIST)
	uint32              mem_size;
	void              * hist_ptr = NULL;
#endif /* MLC_IPC_INIHIST */
	uint32              oemem_mb_lo, oemem_mb_hi;

	MLC_TRACE((MLC_FMT "BIND BGN\n", MLC_IPC_VAL));

	if (self_unit == MLC_UNIT_INV)
	{
		MLC_ASSERT(self_unit != MLC_UNIT_INV);
		bcme          = BCME_ERROR;
		goto mlc_ipc_bind_mlo_ipc_fault;
	}

#if defined(MLC_REBIND)
	if (dev->state == mlc_state_bind_e)
#endif /* MLC_REBIND */
	{
		mlc_ipc_svc_queue_init(dev, ipc);
		// Reset MLC IPC driver state before initializing
		for (mlo_unit = 0; mlo_unit < dev->max_unit; ++mlo_unit)
		{
			initiator = &ipc->initiator[mlo_unit];
			responder = &ipc->responder[mlo_unit];
			memset(initiator, 0, sizeof(mlc_ipc_trans_t));
			memset(responder, 0, sizeof(mlc_ipc_trans_t));
			initiator->mlo_role  = responder->mlo_role  = mlc_ipc_role_undefined_e;
			initiator->flag      = responder->flag      = 0;
			initiator->peer_unit = responder->peer_unit = MLC_UNIT_INV;
			initiator->trs_id    = responder->trs_id    = MLC_IPC_MBOX_INV;
			initiator->cmd_word  = responder->cmd_word  = (0U
				| BCM_SBF(mlc_ipc_trs_control_halt_e, MLC_IPC_TRS_CMD)
				| BCM_SBF(((uint32)self_unit), MLC_IPC_TRS_SA)
				| BCM_SBF(mlo_unit, MLC_IPC_TRS_DA)
				| BCM_SBF(((uint32)initiator->trs_id), MLC_IPC_TRS_ID));
			initiator->mbox_regs = responder->mbox_regs =  NULL;
		} // iterate dev->max_unit
#if defined(MLC_REBIND)
	}
#endif /* MLC_REBIND */

	for (ap_unit = 0; ap_unit < PCIE_IPC_AP_UNIT_MAX; ++ap_unit)
	{
		peer_unit = mlo_ipc->sys.mlo_unit[ap_unit]; // get mlo_unit assigned

		if ((peer_unit == self_unit) || (peer_unit == MLC_UNIT_INV)) continue;

#if defined(MLC_REBIND)
		if ((dev->state == mlc_state_active_e) &&
			!MLO_UNIT_IS_PEND_ACTIVE(dev, peer_unit)) {
			continue;
		}
#endif /* MLC_REBIND */

		initiator = &ipc->initiator[peer_unit];
		responder = &ipc->responder[peer_unit];

#if defined(MLC_REBIND)
		if (dev->state != mlc_state_bind_e) {
			MLC_ASSERT(ipc->oemem[peer_unit].va != NULL);
			oemem_ptr = ipc->oemem[peer_unit].va;
#if defined(MLC_IPC_INIHIST)
			if (self_unit == MLC_UNIT_MAP) {
				MLC_ASSERT(initiator->hist.base != NULL);
				hist_ptr = initiator->hist.base;
			}
#endif /* MLC_IPC_INIHIST */
		} else
#endif /* MLC_REBIND */
		{
			/* Allocate OOB memory for MLC to use in ACCESS_XX_DMA/TAB transaction
			 * The HW design MAP(initiator) ACCESS_RD_DMA AAP has two phases
			 *   1. Initiator MAP send trs ACCESS_RD_DMA request to AAP
			 *   2. AAP generate Response trs and DMA src(trs:word3, word2) to
			 *      dest(MAP's MLC mem pool)
			 *   3. MAP MLC DMA src(MLC mem pool) to dest(ap_oobp[resp trs:sa])
			 *   4. MAP generate interrupt to notify CPU
			 * The MAP(initiator) ACCESS_WR_DMA AAP has two phases too.
			 *   1. Initiator MAP send trs ACCESS_WR_DMA request to AAP and DMA
			 *      src(ap_oobp[req trs:da]) to dest(AAP's MLC mem pool)
			 *   2. AAP DMA src(MLC mem pool) to dest(trs:word3, word2)
			 *   3. After DMA done AAP generate response trs to MAP
			 *
			 * Here we allocate MLC_IPC_OEMEM_TOT_SIZE DMA buffer.
			 *   The first 1KBytes (say MLC_IPC_OEMEM_LOCAL buffer) is used for
			 *   Step3 dest(ap_oobp[resp trs:sa]) of initiator ACCESS_RD_DMA/TAB
			 *   or Step1 src(ap_oobp[req trs:da]) of ACCESS_WR_DMA/TAB.
			 *   The second 1KBytes (say MLC_IPC_OEMEM_MBOX buffer) is used for
			 *   Step2 dest(trs:word3, word2) of initiator ACCESS_WR_DMA/TAB
			 *   to aggregate more informations in one MLC Sync command.
			 *
			 * Note: 16 bytes alignment to match to MLC_DMA_IPC CH6/7 DMA_BL_16.
			 */
			oemem_ptr = DMA_ALLOC_CONSISTENT(dev->osh, MLC_IPC_OEMEM_TOT_SIZE, 4,
				&ipc->oemem[peer_unit]._alloced, &ipc->oemem[peer_unit].pa, NULL);
			if (oemem_ptr == (void*)NULL)
			{
				MLC_ERROR((MLC_FMT "malloc oemem size %u peer %s failure\n",
					MLC_IPC_VAL, MLC_IPC_OEMEM_TOT_SIZE,
					mlc_ap_name(peer_unit)));
				MLC_ASSERT(oemem_ptr != (void*)NULL);
				bcme = BCME_NOMEM;
				goto mlc_ipc_bind_mlo_ipc_fault;
			}
#if defined(MLC_IPC_INIHIST)
			if (self_unit == MLC_UNIT_MAP) {
				mem_size = MLC_IPC_INIHIST_DEPTH * sizeof(mlc_ipc_trs_t);
				hist_ptr = MALLOCZ(dev->osh, mem_size);
				if (hist_ptr == (void *)NULL)
				{
					MLC_ERROR((MLC_FMT "malloc hist size %u peer %s failure\n",
						MLC_IPC_VAL, mem_size, mlc_ap_name(peer_unit)));
					MLC_ASSERT(hist_ptr != NULL);
					bcme = BCME_NOMEM;
					goto mlc_ipc_bind_mlo_ipc_fault;
				}
			}
#endif /* MLC_IPC_INIHIST */
		}

		// Save into mlo_ipc_ap, so peers can fetch at link time
		// Publish the address of MLC_IPC_OEMEM_MBOX.
		ipc->oemem[peer_unit].va        = oemem_ptr;
		oemem_mb_lo = MLC_IPC_OEMEM_MBOX(PHYSADDRLO(ipc->oemem[peer_unit].pa));
		oemem_mb_hi = PHYSADDRHI(ipc->oemem[peer_unit].pa);
#if !defined(DONGLEBUILD)
		if (BUSTYPE(dev->sih->bustype) == PCI_BUS) {
			oemem_mb_hi = MLC_HOSTADDR64_HI32(oemem_mb_hi);
		}
#endif
		HADDR64_LO_SET(mlo_ipc_ap->oemem_haddr64[peer_unit],
			OSL_SLICE1_V2A(dev->osh, oemem_mb_hi, oemem_mb_lo));
		HADDR64_HI_SET(mlo_ipc_ap->oemem_haddr64[peer_unit], oemem_mb_hi);
		MLC_TRACE((MLC_FMT "OEMEM[%s]" MLC_UINT_FMT "= malloc %u\n",
			MLC_IPC_VAL, mlc_ap_name(peer_unit),
			(uintptr)ipc->oemem[peer_unit].va,
			ipc->oemem[peer_unit]._alloced));

		// Initialize initiator
		initiator->mlo_role             = mlc_ipc_role_initiator_e;
		initiator->flag                 = 0;
		initiator->peer_unit            = peer_unit;
		initiator->trs_id               =
			mlc_ipc_topology[self_unit][peer_unit].initiator;
		initiator->cmd_word             = (0U
			| BCM_SBF(self_unit, MLC_IPC_TRS_SA)
			| BCM_SBF(peer_unit, MLC_IPC_TRS_DA)
			| BCM_SBF(initiator->trs_id, MLC_IPC_TRS_ID));
		initiator->mbox_regs = &dev->regs->ipc.mbox[initiator->trs_id];
		MLC_STATS_EXPR(initiator->stats.rqst_cnt    = 0U);
		MLC_STATS_EXPR(initiator->stats.resp_cnt    = 0U);
		MLC_STATS_EXPR(initiator->stats.fail_cnt    = 0U);
		MLC_STATS_EXPR(initiator->stats.loop_hwm    = 0U);
		MLC_STATS_EXPR(initiator->rtt.hwm           = 0U);
		MLC_STATS_EXPR(initiator->rtt.word0         = 0U);
		MLC_STATS_EXPR(initiator->rtt.word1         = 0U);
		MLC_STATS_EXPR(initiator->war.ipcmem_cnt    = 0U);
		MLC_STATS_EXPR(initiator->war.drop_presp_cnt = 0U);
		MLC_STATS_EXPR(initiator->war.reset_cnt     = 0U);
		initiator->rty.cnt              = 0;
		initiator->rty.prev_seq         = (uint16)-1; // Not applicable
		initiator->rty.cnt_tot          = 0U;
		initiator->rty.cnt_max          = 0U;
#if defined(MLC_IPC_INIHIST)
		if (hist_ptr) {
			initiator->hist.depth           = MLC_IPC_INIHIST_DEPTH;
			initiator->hist.idx             = 0U;
			initiator->hist.base            = (mlc_ipc_trs_t *)hist_ptr;
		}
#endif /* MLC_IPC_INIHIST */
		initiator->grp_rqst.trs_seq     = 0U;
		initiator->grp_rqst.trs_bytes   = 0U;
		initiator->grp_rqst.trs_base    = MLC_IPC_OEMEM_LOCAL(ipc->oemem[peer_unit].va);
		initiator->grp_rqst.trs_cur     = initiator->grp_rqst.trs_base;

		ipc->trans[initiator->trs_id]   = initiator;

		// Initialize responder
		responder->mlo_role             = mlc_ipc_role_responder_e;
		responder->flag                 = 0;
		responder->peer_unit            = peer_unit;
		responder->trs_id               =
			mlc_ipc_topology[self_unit][peer_unit].responder;
		responder->cmd_word             = (0U
			| BCM_SBF(self_unit, MLC_IPC_TRS_SA)
			| BCM_SBF(peer_unit, MLC_IPC_TRS_DA)
			| BCM_SBF(responder->trs_id, MLC_IPC_TRS_ID));
		responder->mbox_regs = &dev->regs->ipc.mbox[responder->trs_id];
		MLC_STATS_EXPR(responder->stats.rqst_cnt    = 0U);
		MLC_STATS_EXPR(responder->stats.resp_cnt    = 0U);
		MLC_STATS_EXPR(responder->stats.fail_cnt    = 0U); // Not applicable
		MLC_STATS_EXPR(responder->stats.loop_hwm    = 0U); // Not applicable
		MLC_STATS_EXPR(responder->rtt.hwm           = 0U); // Not applicable
		MLC_STATS_EXPR(responder->rtt.word0         = 0U); // Not applicable
		MLC_STATS_EXPR(responder->rtt.word1         = 0U); // Not applicable
		MLC_STATS_EXPR(responder->war.ipcmem_cnt    = 0U);
		MLC_STATS_EXPR(responder->war.drop_presp_cnt = 0U);
		MLC_STATS_EXPR(responder->war.reset_cnt     = 0U);
		responder->rty.cnt              = 0;
		responder->rty.prev_seq         = (uint16)-1;
		responder->rty.cnt_tot          = 0U;
		responder->rty.cnt_max          = 0U;

		responder->grp_rqst.trs_seq     = 0U;
		responder->grp_rqst.trs_bytes   = 0U;
		responder->grp_rqst.trs_base    = (void *)MLC_IPC_OEMEM_MBOX((uintptr)
			ipc->oemem[peer_unit].va);
		responder->grp_rqst.trs_cur     = responder->grp_rqst.trs_base;

		ipc->trans[responder->trs_id]   = responder;

	} // iterate PCIE_IPC_AP_UNIT_MAX

	MLC_TRACE((MLC_FMT "BIND END\n", MLC_IPC_VAL));
	return bcme;

mlc_ipc_bind_mlo_ipc_fault:

	// Release allocated resources
	for (peer_unit = 0; peer_unit < dev->max_unit; ++peer_unit)
	{
		if (ipc->oemem[peer_unit].va) {
			DMA_FREE_CONSISTENT(dev->osh, ipc->oemem[peer_unit].va,
				ipc->oemem[peer_unit]._alloced, ipc->oemem[peer_unit].pa, 0);
			ipc->oemem[peer_unit].va = NULL;
			HADDR64_ZERO(mlo_ipc_ap->oemem_haddr64[peer_unit]);
		}

#if defined(MLC_IPC_INIHIST)
		initiator = &ipc->initiator[peer_unit];
		if (initiator->hist.base) {
			mem_size = MLC_IPC_INIHIST_DEPTH * sizeof(mlc_ipc_trs_t);
			MFREE(dev->osh, initiator->hist.base, mem_size);
			initiator->hist.base = NULL;
		}
#endif /* MLC_IPC_INIHIST */
	}

	MLC_TRACE((MLC_FMT "BIND FAULT %d\n", MLC_IPC_VAL, bcme));
	return bcme;
} // mlc_ipc_bind_mlo_ipc

/*
 * +--------------------------------------------------------------------------+
 *  IPC device driver LINK to peer's MLO IPC
 * +--------------------------------------------------------------------------+
 */

int // Link to peer AP's MLO IPC
BCMATTACHMLOFN(mlc_ipc_link_mlo_ipc)(mlc_ipc_t * ipc, mlo_ipc_t * mlo_ipc)
{
	uint32          v32, dma;               // dma descriptor template
	uint8           self_unit, peer_unit, trs_id;

	mlc_dev_t     * dev         = MLC_DEV(ipc); // ipc->dev
	mlc_regs_t    * regs        = dev->regs;
	int             bcme        = BCME_OK;

	MLC_TRACE((MLC_FMT "LINK BGN\n", MLC_IPC_VAL));

	// ipc_poll_timeout: maximum times to poll before aborting the POLL command
	MLC_WR_REG_NAME(MLC_IPC, regs, top, ipc_poll_timeout, MLC_IPC_POLL_MAXIMUM);
	// ipc_timer_unit: interval between each POLL attempt
	MLC_WR_REG_NAME(MLC_IPC, regs, top, ipc_timer_unit, MLC_IPC_POLL_INTERVAL);

	/*
	 * The final HW design MAP(initiator) ACCESS_RD_DMA AAP has two phases
	 * 1. Initiator MAP send trs ACCESS_RD_DMA request to AAP
	 * 2. AAP generate Response trs and DMA src(trs:word3, word2) to dest(MAP's MLC mem pool)
	 * 3. MAP MLC DMA src(MLC mem pool) to dest(ap_oobp[resp trs:sa])
	 * 4. MAP generate interrupt to notify CPU
	 *
	 * The MAP(initiator) ACCESS_WR_DMA AAP has two phases too.
	 * 1. Initiator MAP send trs ACCESS_WR_DMA request to AAP and DMA
	 *      src(ap_oobp[req trs:da]) to dest(AAP's MLC mem pool)
	 * 2. AAP DMA src(MLC mem pool) to dest(trs:word3, word2)
	 * 3. After DMA done AAP generate response trs to MAP
	 *
	 * MAP issues a "WR_DMA or WR_TBL" to AAP1.
	 *    HW uses OOBP_ADDR register with "DA" field of TRS in Initiator at MAP.
	 * MAP issues a "RD_DMA or RD_TBL" to AAP1
	 *    HW uses OOBP_ADDR register with "SA" field of TRS in Responder at MAP
	 */
	self_unit      = dev->mlo_unit;
	for (peer_unit = 0; peer_unit < mlo_total(dev); peer_unit++)
	{
		uint32 oemem_local_lo, oemem_local_hi;
		mlc_ipc_trans_t   * initiator;
		mlc_ipc_trans_t   * responder;

		if (self_unit == peer_unit) continue;

		if (!MLO_UNIT_IS_ACTIVE(dev, peer_unit) &&
			!MLO_UNIT_IS_PEND_ACTIVE(dev, peer_unit)) {
			continue;
		}

		initiator           = &ipc->initiator[peer_unit];
		responder           = &ipc->responder[peer_unit];
		MLC_ASSERT(ipc->trans[initiator->trs_id] == initiator); // See bind
		MLC_ASSERT(ipc->trans[responder->trs_id] == responder); // See bind

		ipc->enab_bitmap   |= (1 << initiator->trs_id)
		                    | (1 << responder->trs_id);

		ipc->initiator_trs_bitmap |= (1 << initiator->trs_id);
		ipc->responder_trs_bitmap |= (1 << responder->trs_id);

#if defined(MLC_REBIND)
		if ((dev->state == mlc_state_active_e) && MLO_UNIT_IS_ACTIVE(dev, peer_unit)) {
			continue;
		}
#endif /* MLC_REBIND */

		/*
		 * Initiator's Rx TRS ID INT is not enabled as initiator always busy
		 * loop polls for RESPONSE for both mlc_access() as well as mlc_sync().
		 *
		 * Only Responder's Rx TRS ID is enabled, along with INTV corresponding
		 * to command word's 3b INTV values. Value 0 is reserved for the well
		 * known HW commands and INTV is not enabled, as mlc_access busy loop
		 * polls for RESPONSE arrival.
		 *
		 * ipc_intstatus:
		 *    [b31] [b30] [b29..b24]    [b23..b16]    [b15..b08]    [b07..b00]
		 *     HALT  WDOG TRSID_BMAP    TRS56_INTV    TRS34_INTV    TRS01_INTV
		 *
		 * See mlc_sync_mode_t for cmd word INTV values.
		 */
		trs_id              = responder->trs_id;
		mlc_intr_enable(dev->osh, MLC_INTR_IPC,
			BCM_SBF((1 << trs_id),  MLC_IPC_INT_TRS_ID_MAP)  |
			MLC_IPC_TRS_ID_INTV(trs_id, mlc_sync_mode_isr_e) |
			MLC_IPC_TRS_ID_INTV(trs_id, mlc_sync_mode_dpc_e) |
			MLC_IPC_TRS_ID_INTV(trs_id, mlc_sync_mode_evt_e));

		// All oemem are local.
		// Config address of MLC_IPC_OEMEM_LOCAL to HW
		oemem_local_lo = MLC_IPC_OEMEM_LOCAL(PHYSADDRLO(ipc->oemem[peer_unit].pa));
		oemem_local_hi = PHYSADDRHI(ipc->oemem[peer_unit].pa);
#if !defined(DONGLEBUILD)
		if (BUSTYPE(dev->sih->bustype) == PCI_BUS) {
			oemem_local_hi = MLC_HOSTADDR64_HI32(oemem_local_hi);
		}
#endif
		MLC_WR_REG_NAME(MLC_IPC, regs, ipc, ap_oobp[peer_unit].addr_lo,
			OSL_SLICE1_V2A(dev->osh, oemem_local_hi, oemem_local_lo));
		MLC_WR_REG_NAME(MLC_IPC, regs, ipc, ap_oobp[peer_unit].addr_hi, oemem_local_hi);
	}

	// Add experimental WDOG feature and HALT command interrupts
	mlc_intr_enable(dev->osh, MLC_INTR_IPC,
		BCM_SBIT(MLC_IPC_INT_WDOG) |
		BCM_SBIT(MLC_IPC_INT_HALT));

	// Same dma template for all TRS(even and odd trs id)
	// oemem is in cached memory. May be used as Src or Dst in Access DMA.
	// MLC use PCIe small region crossing chip, so ADDREXT can be set to 0.
	// Normally system should not need ADDREXT.
	dma = (0U
		| BCM_SBIT(MLC_IPC_TRS_CTRL_IPCTRS_EN)          // Enable TRS
		| BCM_SBIT(MLC_IPC_TRS_CTRL_IPCTRS_SANOTPCIE)   // DMA Src NotPCIe
		| BCM_SBIT(MLC_IPC_TRS_CTRL_IPCTRS_SACOHERENT)  // Src Coherent
		| BCM_SBF(0, MLC_IPC_TRS_CTRL_IPCTRS_SAADDREXT) // Src AddrExt is 2b00
		| BCM_SBIT(MLC_IPC_TRS_CTRL_IPCTRS_DANOTPCIE)   // DMA Dst NotPcie
		| BCM_SBIT(MLC_IPC_TRS_CTRL_IPCTRS_DACOHERENT)  // Dst Coherent
		| BCM_SBF(0, MLC_IPC_TRS_CTRL_IPCTRS_DAADDREXT)); // Dst AddrExt is 2b00
#ifdef BCMMLCDBG
	dma |= BCM_SBIT(MLC_IPC_TRS_CTRL_IPCTRS_DAPERDESCWC); // PUSH WaitComplete
#endif

	// Per TRS, configure it's DMA template and enable the TRS
	for (trs_id = 0; trs_id < MLC_MBOX_MAX; ++trs_id)
	{
		// two trs packed into single trs_ctrl register
		uint32      idx     = trs_id / 2;

		if ((ipc->enab_bitmap & (1 << trs_id)) == 0) continue;

		v32 = MLC_RD_REG_NAME(MLC_IPC, regs, ipc, trs_ctrl[idx]);
		v32 |= ((trs_id % 2) == 0) ?
			BCM_SBF(dma, MLC_IPC_TRS_CTRL_EVEN) :
			BCM_SBF(dma, MLC_IPC_TRS_CTRL_ODD);
		MLC_WR_REG_NAME(MLC_IPC, regs, ipc, trs_ctrl[idx], v32);
	}

	MLC_TRACE((MLC_FMT "LINK END enab_bitmap 0x%04x\n",
		MLC_IPC_VAL, ipc->enab_bitmap));

	return bcme;
} // mlc_ipc_link_mlo_ipc

/*
 * +--------------------------------------------------------------------------+
 *
 *  Exported API: mlc_access()
 *
 *  MLO Peer Register, Memory & Table Access Application Programmer's Interface
 *
 *  All accesses are done in a synchronous mode with busy loop polling for
 *  IPC Response transaction arrival. On Peer AP, the Access Request command
 *  is serviced directly by MLC hardware. A peer MLC may respond with a failure
 *  for a poll izero/non-zero transition command.
 * +--------------------------------------------------------------------------+
 */

int // Perform an access into a peer's address space
mlc_access(void *_dev, uint8 peer_unit,
           mlc_access_op_t access_op, mlc_access_addr_t addr_type,
           haddr64_t peer_haddr64, void * self_daddr32_p,
           uint32 op_param)
{
	uint32              busy_loop, retry_max;
	int                 sync_rc;
	mlc_ipc_trans_t   * initiator;
	mlc_ipc_trs_t     * trs_rqst;

	mlc_dev_t	  * dev	    = (mlc_dev_t *)_dev;
	mlc_ipc_t         * ipc     = &dev->ipc;
	mlc_regs_t        * regs    = dev->regs;
	wlc_info_t	  * wlc     = (wlc_info_t*)dev->wlc;

	if (dev->state < mlc_state_sync_e)
		return BCME_NOTREADY;

	MLC_TRACE((MLC_FMT "Access %s::%s:%s[" HADDR64_FMT " ] %p param 0x%08x\n",
		MLC_IPC_VAL, mlc_ap_name(peer_unit), _mlc_access_op_name(access_op),
		_mlc_addr_type_name(addr_type), HADDR64_VAL(peer_haddr64), self_daddr32_p,
		op_param));
	MLC_ASSERT(peer_unit        < dev->max_unit);
	MLC_ASSERT(access_op        < mlc_access_op_max_e);
	MLC_ASSERT(addr_type        < mlc_addr_type_max_e);
	MLC_ASSERT(!HADDR64_IS_ZERO(peer_haddr64));
	MLC_ASSERT(self_daddr32_p   != NULL);

	initiator               = &ipc->initiator[peer_unit];
	trs_rqst                = &initiator->trs_rqst;
	MLC_ASSERT(initiator->mlo_role  == mlc_ipc_role_initiator_e);
	MLC_ASSERT(initiator->peer_unit == peer_unit);
	MLC_ASSERT(isclr(&initiator->flag, IPC_FLAG_PEND_RESP));

	trs_rqst->word0         = initiator->cmd_word; // Use Template[sa, da, id]
	switch (addr_type)
	{
		case mlc_addr_reg_e:  MLC_ASSERT(access_op < mlc_access_op_max_e);
			busy_loop       = MLC_ACCESS_LOOP_REG;
			trs_rqst->cmd   = mlc_ipc_trs_access_rd_reg_e + access_op;
			break;
		case mlc_addr_mem_e:  MLC_ASSERT(access_op <= mlc_access_wr_e);
			busy_loop       = MLC_ACCESS_LOOP_MEM;
			trs_rqst->cmd   = mlc_ipc_trs_access_rd_mem_e + access_op;
			break;
		case mlc_addr_dma_e:  MLC_ASSERT(access_op <= mlc_access_wr_e);
			busy_loop       = MLC_ACCESS_LOOP_DMA;
			trs_rqst->cmd   = mlc_ipc_trs_access_rd_dma_e + access_op;
			break;
		case mlc_addr_tbl_e:  MLC_ASSERT(access_op <= mlc_access_wr_e);
			busy_loop       = MLC_ACCESS_LOOP_TBL;
			trs_rqst->cmd   = mlc_ipc_trs_access_rd_dma_e + access_op;
			break;
		default:
			MLC_ERROR((MLC_FMT "mlc_access addr_type %u error",
				MLC_IPC_VAL, addr_type));
			return BCME_BADARG;
	} // addr_type

	initiator->seq_access++;
	trs_rqst->seq           = (initiator->seq_access & MLC_IPC_SEQ_MASK);

	// As mlc_access is synchronous, no INTV or flag mlc_ipc_trs_cpu_interrupt_e
	trs_rqst->flags         = mlc_ipc_trs_need_response_e;
	trs_rqst->offset	= 0;

	switch (trs_rqst->cmd)      // fixup word1 fo WR, Poll and DMA, TBL
	{
		case mlc_ipc_trs_access_rd_reg_e:
		case mlc_ipc_trs_access_rd_mem_e:
			trs_rqst->word1 = 0U;
			break;
		case mlc_ipc_trs_access_rd_dma_e:
		case mlc_ipc_trs_access_rd_tbl_e:
			trs_rqst->xfer  = op_param; // DMA transfer len
			if (D11REV_GE(wlc->pub->corerev, 141)) {
				trs_rqst->offset  = ((op_param & 0xFFFF0000) >> 16);
			}
			// For debug, clear the first 4 bytes of before dma read
			bzero(MLC_IPC_OEMEM_LOCAL(ipc->oemem[peer_unit].va), 4);
			break;
		case mlc_ipc_trs_access_wr_reg_e:
		case mlc_ipc_trs_access_wr_mem_e:
			trs_rqst->value = *((uint32 *)self_daddr32_p); // 32b WR value
			break;
		case mlc_ipc_trs_access_pz_reg_e:
		case mlc_ipc_trs_access_pl_reg_e:
			trs_rqst->mask  = op_param; // op_param = poll mask
			break;
		case mlc_ipc_trs_access_wr_dma_e:
		case mlc_ipc_trs_access_wr_tbl_e:
			trs_rqst->xfer  = op_param; // DMA transfer len
			if (D11REV_GE(wlc->pub->corerev, 141)) {
				trs_rqst->offset  = ((op_param & 0xFFFF0000) >> 16);
			}

			// Place the data into the MLC_IPC_OEMEM_LOCAL for my MLC to DMA from
			if (self_daddr32_p != MLC_IPC_OEMEM_LOCAL(ipc->oemem[peer_unit].va)) {
				uint8 *sptr = (uint8*)(self_daddr32_p);
				uint8 *dptr =
					(uint8*)(MLC_IPC_OEMEM_LOCAL(ipc->oemem[peer_unit].va));
				if (trs_rqst->offset) {
					dptr += trs_rqst->offset;
					sptr += trs_rqst->offset;
				}
				memcpy(dptr, sptr, (op_param & 0x0000FFFF));
#if !defined(DONGLEBUILD) && !defined(OSL_CACHE_COHERENT)
				/* flush update for device */
				OSL_CACHE_FLUSH(dev->osh, dptr, (op_param & 0x0000FFFF));
#endif /* !DONGLEBUILD && !OSL_CACHE_COHERENT */
			}
			break;
		default:
			MLC_ERROR((MLC_FMT "mlc_access cmd %u error",
				MLC_IPC_VAL, trs_rqst->cmd));
			MLC_ASSERT(0);
			return BCME_BADARG;
	} // trs_rqst::cmd

	trs_rqst->haddr64_lo    = HADDR64_LO(peer_haddr64); // peer address low in word2
	trs_rqst->haddr64_hi    = HADDR64_HI(peer_haddr64); // peer address hi in word3
	// Done composing the TRS Request

	/*
	 * As mlc_access uses busy loop sync mode, in top::ipc_intmask,
	 * bit# BCM_SBF(initiator->trs_id, MLC_IPC_INT_TRS_ID_MAP) MUST be 1b0
	 */

	__mlc_initiator_push(ipc, initiator, regs, FALSE);

	retry_max = (ipc->dev->mlo_unit == MLC_UNIT_MAP) ?
		MLC_SYNC_RETRY_MAX_MAP : MLC_SYNC_RETRY_MAX_AAP;

sync_again:
	/* Poll initiator's RESPONSE trs::seq for a matching REQUEST trs::seq */
	sync_rc = __mlc_initiator_sync(ipc, initiator, regs, busy_loop);

	if (sync_rc == BCME_NOTREADY) {
		/* PSMWD mid-sync; trs_resp unmatched, skip sane()/pull(). */
		return BCME_NOTREADY;
	}

	if (sync_rc == BCME_ERROR)
	{
		MLC_ERROR((MLC_FMT "Timeout Access %s::%s:%s[" HADDR64_FMT " ] %p param 0x%08x\n",
			MLC_IPC_VAL, mlc_ap_name(peer_unit), _mlc_access_op_name(access_op),
			_mlc_addr_type_name(addr_type), HADDR64_VAL(peer_haddr64), self_daddr32_p,
			op_param));
		initiator->rty.cnt++;
		if (initiator->rty.cnt < retry_max) {
			MLC_PRINT(MLC_FMT "Retry Access Sync %s::%s:%s rty cnt %d "
				"rqst[0x%08x 0x%08x 0x%08x 0x%08x]\n", MLC_IPC_VAL,
				mlc_ap_name(peer_unit), _mlc_access_op_name(access_op),
				_mlc_addr_type_name(addr_type), initiator->rty.cnt,
				trs_rqst->word0, trs_rqst->word1, trs_rqst->word2,
				trs_rqst->word3);
			__mlc_initiator_push(ipc, initiator, regs, TRUE);
			goto sync_again;
		}

		_mlc_halt_and_dump(dev);
		return BCME_ERROR;
	} else if (initiator->rty.cnt > 0) {
		MLC_PRINT(MLC_FMT "Resp Access Sync %s::%s:%s rty cnt %d "
			"resp[0x%08x 0x%08x 0x%08x 0x%08x]\n", MLC_IPC_VAL,
			mlc_ap_name(peer_unit), _mlc_access_op_name(access_op),
			_mlc_addr_type_name(addr_type), initiator->rty.cnt,
			initiator->trs_resp.word0, initiator->trs_resp.word1,
			initiator->trs_resp.word2, initiator->trs_resp.word3);
		if (initiator->rty.cnt > initiator->rty.cnt_max) {
			initiator->rty.cnt_max = initiator->rty.cnt;
		}
		initiator->rty.cnt_tot += initiator->rty.cnt;
		initiator->rty.cnt = 0;
	}

	__mlc_initiator_pull(ipc, initiator, regs); // read registers w[1] to w[3]
	if ((initiator->trs_resp.flags & mlc_ipc_trs_fail_response_e) ||
		REINIT_FORCED(dev->wlc, MLC_TIMEOUT))
	{
		MLC_ERROR((MLC_FMT "Failure Access %s::%s:%s[" HADDR64_FMT " ] %p param 0x%08x\n",
			MLC_IPC_VAL, mlc_ap_name(peer_unit), _mlc_access_op_name(access_op),
			_mlc_addr_type_name(addr_type), HADDR64_VAL(peer_haddr64), self_daddr32_p,
			op_param));
		MLC_ERROR((MLC_FMT "Response TRS [0x%08x 0x%08x 0x%08x 0x%08x]\n",
			MLC_IPC_VAL, initiator->trs_resp.u32[0], initiator->trs_resp.u32[1],
			initiator->trs_resp.u32[2], initiator->trs_resp.u32[3]));

		_mlc_halt_and_dump(dev);
		return BCME_ERROR;
	}
	__mlc_initiator_sane(initiator, TRUE); // Sanity of mlc_access TRS Response

	switch (trs_rqst->cmd)
	{
		case mlc_ipc_trs_access_rd_reg_e:
		case mlc_ipc_trs_access_rd_mem_e:
			*((uint32 *)self_daddr32_p) = initiator->trs_resp.value; // word1
			break;
		case mlc_ipc_trs_access_wr_reg_e:
		case mlc_ipc_trs_access_wr_mem_e:
		case mlc_ipc_trs_access_pz_reg_e:
		case mlc_ipc_trs_access_pl_reg_e:
		case mlc_ipc_trs_access_wr_dma_e:
		case mlc_ipc_trs_access_wr_tbl_e:
			break;
		case mlc_ipc_trs_access_rd_dma_e:
		case mlc_ipc_trs_access_rd_tbl_e:
		{
			// Store the data from the MLC_IPC_OEMEM_LOCAL which my
			// MLC DMA from its internal mem pool.
			uint8 *dptr = (uint8*)self_daddr32_p;
			uint8 *sptr = (uint8*)(MLC_IPC_OEMEM_LOCAL(ipc->oemem[peer_unit].va));
			if (trs_rqst->offset) {
				sptr += trs_rqst->offset;
				dptr += trs_rqst->offset;
			}
#if !defined(DONGLEBUILD) && !defined(OSL_CACHE_COHERENT)
			/* make sure sptr is invalidated to pick up DMA'ed updated */
			OSL_CACHE_INV(dev->osh, sptr, (op_param & 0x0000FFFF));
#endif /* !DONGLEBUILD && !OSL_CACHE_COHERENT */
			memcpy(dptr, sptr, (op_param & 0x0000FFFF));
			break;
		}
		default:
			return BCME_BADARG;
	} // trs_rqst::cmd

	return BCME_OK;
} // mlc_access

/*
 * +--------------------------------------------------------------------------+
 *
 *  Exported API: mlc_sync()
 *
 *  Issue an action at the peer AP in ISR or DPC context, synchronously polling
 *  for a response of the action completion or acknowledgement of its reception.
 *
 *  Unlike mlc_access(), in mlc_sync(), the three word parameters in the message
 *  are directly opaquely transferred from the mlc_sync_msg::rqst into the TRS
 *  retrieved from the TRS and delivered to the calling application via the
 *  mlc_sync_msg::resp. The initiator only interprets the command word in the
 *  TRS request and TRS response.
 *
 *  A BCME_ERROR is returned if the TRS::response command word is flagged with
 *  a failure condition by the peer.
 *
 *  defer_sync_done:
 *  - If TRUE, MLC IPC will store request contexts like svc_idx, sync_msg and
 *    defers the poll for response. User has to check for sync complete using
 *    mlc_sync_done() before accessing the reponse.
 *  - If FALSE, MLC IPC will synchronize an action at the peer with
 *    CPU UpperMAC in the loop
 * +--------------------------------------------------------------------------+
 */

// Helper function to poll for mlc sync response
static int _mlc_sync_initiator_sync(mlc_ipc_t * ipc, mlc_ipc_trans_t * initiator,
	mlc_regs_t * regs, mlc_sync_msg_t * sync_msg, mlc_sync_svc_t svc_idx,
	bool need_response, bool need_sync);

int
mlc_sync(void *_dev, uint8 peer_unit, mlc_sync_svc_t svc_idx, mlc_sync_mode_t sync_mode,
         mlc_sync_msg_t * sync_msg, bool need_response, bool defer_sync_done)
{
	uint8               seq_sync;
	mlc_ipc_trans_t   * initiator;
	mlc_ipc_trs_t     * trs_rqst;

	mlc_dev_t	  * dev	    = (mlc_dev_t *)_dev;
	mlc_ipc_t         * ipc     = &dev->ipc;
	mlc_regs_t        * regs    = dev->regs;
	int                 bcme    = BCME_OK;

	MLC_AUDIT_DEV(dev);

	if (dev->state < mlc_state_sync_e)
		return BCME_NOTREADY;

	MLC_ASSERT(sync_msg     != NULL);
	MLC_TRACE((MLC_FMT "Sync %s::%s::%s rqst[0x%08x 0x%08x 0x%08x]\n",
		MLC_IPC_VAL, mlc_ap_name(peer_unit),
		mlc_sync_svc_name(svc_idx), _mlc_sync_mode_name(sync_mode),
		sync_msg->rqst[0], sync_msg->rqst[1], sync_msg->rqst[2]));
	MLC_ASSERT(peer_unit    <  dev->max_unit);
	MLC_ASSERT(svc_idx      <  mlc_sync_svc_max_e);
	MLC_ASSERT(sync_mode    != 0); // trs::intv 0 reserved for mlc_access cmds
	MLC_ASSERT(sync_mode    <  mlc_sync_mode_max_e);

	initiator               = &ipc->initiator[peer_unit];
	MLC_ASSERT(initiator->mlo_role  == mlc_ipc_role_initiator_e);
	MLC_ASSERT(initiator->peer_unit == peer_unit);
	MLC_ASSERT(isclr(&initiator->flag, IPC_FLAG_PEND_RESP));
	if (isset(&initiator->flag, IPC_FLAG_GRP_RQST_START)) {
		mlc_ipc_trs_grp_t * grp_rqst = &initiator->grp_rqst;

		// Check if grp sync is full ?
		if ((grp_rqst->trs_bytes >= MLC_IPC_GRP_SIZE) && ipc->sync_grp_full_cb) {
			ipc->sync_grp_full_cb(ipc->wlc_ctx);
		}
	}

	trs_rqst                = &initiator->trs_rqst;
	trs_rqst->word0         = initiator->cmd_word; // Use Template[sa, da, id]
	trs_rqst->cmd           = svc_idx + mlc_ipc_trs_cmd_software_e;
	if (isset(&initiator->flag, IPC_FLAG_GRP_RQST_START)) {
		mlc_ipc_trs_grp_t * grp_rqst = &initiator->grp_rqst;
		grp_rqst->trs_seq++;
		seq_sync = grp_rqst->trs_seq;
	} else {
		initiator->seq_sync++;
		seq_sync = initiator->seq_sync;
	}

	trs_rqst->seq           = (seq_sync & MLC_IPC_SEQ_MASK);
	trs_rqst->intv          = sync_mode; // ISR, DPC, EVT
	trs_rqst->flags         = mlc_ipc_trs_cpu_interrupt_e
	                        | mlc_ipc_trs_need_response_e;
	trs_rqst->word1         = sync_msg->rqst[0];
	trs_rqst->word2         = sync_msg->rqst[1];
	trs_rqst->word3         = sync_msg->rqst[2];

	// Done composing the TRS Request

	if (isset(&initiator->flag, IPC_FLAG_GRP_RQST_START)) {
		MLC_ASSERT(svc_idx == mlc_sync_svc_urpc_e);
		__mlc_initiator_push_grp(initiator);
	} else {
		/*
		 * As mlc_access uses busy loop sync mode, in top::ipc_intmask,
		 * bit# BCM_SBF(initiator->trs_id, MLC_IPC_INT_TRS_ID_MAP) MUST be 1b0
		 */

		if (defer_sync_done) {
			mlc_sync_defer_ctx_t * defer_ctx;

			// Save request context and defer poll for response
			defer_ctx = &ipc->defer_ctx[peer_unit];
			defer_ctx->sync_msg        = sync_msg;
			defer_ctx->svc_idx         = svc_idx;
			defer_ctx->need_response  = need_response;
			__mlc_initiator_push(ipc, initiator, regs, FALSE);
		} else {
			bcme = _mlc_sync_initiator_sync(ipc, initiator, regs,
				sync_msg, svc_idx, need_response, TRUE);
		}
	}

	return bcme;
} // mlc_sync

static bool
_mlc_sync_remote_pending(mlc_ipc_t *ipc, mlc_ipc_trans_t *initiator, mlc_regs_t * regs)
{
	mlc_ipc_trans_t * responder = &ipc->responder[initiator->peer_unit];
	mlc_ipc_trs_t   * trs_rqst  = &responder->trs_rqst;

	__mlc_responder_pull(responder, regs);
	if ((responder->trs_id == trs_rqst->id) && __mlc_responder_sane(responder) &&
		(responder->rty.prev_seq != trs_rqst->seq)) {
		return TRUE;
	}
	return FALSE;
}

static void
mlc_sync_map_deny_aap_rqst(mlc_ipc_t *ipc, mlc_ipc_trans_t *initiator, mlc_regs_t * regs)
{
	if (ipc->dev->mlo_unit == MLC_UNIT_MAP) {
		mlc_ipc_trans_t * responder = &ipc->responder[initiator->peer_unit];
		mlc_ipc_trs_t   * trs_rqst  = &responder->trs_rqst;
		mlc_ipc_trs_t   * trs_resp  = &responder->trs_resp;

		MLC_INFO((MLC_FMT "Receive Sync request pending from %s, deny it\n",
			MLC_IPC_VAL, mlc_ap_name(initiator->peer_unit)));

		__mlc_ipc_svc_queue_elem_set_ignore(ipc,
			trs_rqst->id, trs_rqst->seq);

		trs_resp->cmd_word = responder->cmd_word;
		trs_resp->cmd = trs_rqst->cmd;
		trs_resp->seq = trs_rqst->seq;
		trs_resp->intv = trs_rqst->intv;
		trs_resp->flags = mlc_ipc_trs_form_response_e |
			mlc_ipc_trs_fail_response_e;

		__mlc_responder_push(ipc, responder, regs,
			(trs_rqst->flags & mlc_ipc_trs_need_response_e));
	}
}

static void
mlc_sync_reject_aap_rqst(mlc_ipc_t * ipc, mlc_ipc_trans_t * initiator,
	mlc_sync_msg_t * sync_msg, mlc_sync_svc_t svc_idx, bool need_response)
{
	/* Do not even try to post the message. The message will be ignored by
	 * MAP anyway, as it is awaiting the processing of Sync response.
	 */
	if (need_response) {
		sync_msg->resp[0] = sync_msg->rqst[0];
		sync_msg->resp[1] = sync_msg->rqst[0];
		sync_msg->resp[2] = sync_msg->rqst[0];
	}
	MLC_INFO((MLC_FMT
		"MAP Sync pending, reject %s::%s rqst[0x%08x 0x%08x 0x%08x]\n",
		MLC_IPC_VAL, mlc_ap_name(initiator->peer_unit),
		mlc_sync_svc_name(svc_idx),
		sync_msg->rqst[0], sync_msg->rqst[1], sync_msg->rqst[2]));
	clrbit(&initiator->flag, IPC_FLAG_PEND_RESP);
}

// Helper function to poll for mlc sync response
static int
_mlc_sync_initiator_sync(mlc_ipc_t * ipc, mlc_ipc_trans_t * initiator, mlc_regs_t * regs,
	mlc_sync_msg_t * sync_msg, mlc_sync_svc_t svc_idx, bool need_response, bool need_push)
{
	mlc_dev_t	  * dev;
	uint32              busy_loop, retry_max;
	int                 sync_rc;
	MLC_STATS_EXPR(uint32 rtt_start);
	MLC_STATS_EXPR(uint32 rtt_end);

	dev = MLC_DEV(ipc);
	BCM_REFERENCE(dev);
	MLC_STATS_EXPR(rtt_start = (time_us_t)OSL_SYSUPTIME_US());
	busy_loop = MLC_SYNC_LOOP;
	retry_max = (ipc->dev->mlo_unit == MLC_UNIT_MAP) ?
		MLC_SYNC_RETRY_MAX_MAP : MLC_SYNC_RETRY_MAX_AAP;

	/* For AAP, don't post new request upon remote SYNC detection.
	 * Note; Don't put this in loop as it might cause a race where AAP
	 * cancels the request but MAP might serve the request!
	 */
	if (ipc->dev->mlo_unit != MLC_UNIT_MAP &&
		_mlc_sync_remote_pending(ipc, initiator, regs)) {
		mlc_sync_reject_aap_rqst(ipc, initiator, sync_msg,
			svc_idx, need_response);
		return BCME_BUSY;
	}
sync_again:

	/* Fix to avoid CPU deadlock when MAP is waiting on MLC Sync response, AAP
	 * is also waiting on MLC Sync response. On MAP, respond with MLC Sync response
	 * failure back to AAP. AAP completes its execution and then handle MLC Sync
	 * request from MAP and respond to it. Note; running in loop!
	 */
	if (ipc->dev->mlo_unit == MLC_UNIT_MAP &&
		_mlc_sync_remote_pending(ipc, initiator, regs)) {
		mlc_sync_map_deny_aap_rqst(ipc, initiator, regs);
	}

	if (need_push) {
		__mlc_initiator_push(ipc, initiator, regs, FALSE);
		need_push = FALSE;
	}

	/* Poll initiator's RESPONSE trs::seq for a matching REQUEST trs::seq */
	sync_rc = __mlc_initiator_sync(ipc, initiator, regs, busy_loop);

	if (sync_rc == BCME_NOTREADY) {
		/* PSMWD mid-sync; trs_resp unmatched, skip sane()/pull(). */
		return BCME_NOTREADY;
	}

	if (sync_rc == BCME_ERROR)
	{
		initiator->rty.cnt++;
		MLC_ERROR((MLC_FMT
			"Timeout Sync %s::%s rqst[0x%08x 0x%08x 0x%08x]\n",
			MLC_IPC_VAL, mlc_ap_name(initiator->peer_unit),
			mlc_sync_svc_name(svc_idx),
			sync_msg->rqst[0], sync_msg->rqst[1], sync_msg->rqst[2]));

		if (initiator->rty.cnt < retry_max) {
			mlc_ipc_trs_t *trs_rqst = &initiator->trs_rqst;

			MLC_PRINT(MLC_FMT "Retry Sync %s::%s rty cnt %d "
				"rqst[0x%08x 0x%08x 0x%08x 0x%08x]\n", MLC_IPC_VAL,
				mlc_ap_name(initiator->peer_unit),
				mlc_sync_svc_name(svc_idx), initiator->rty.cnt,
				trs_rqst->word0, trs_rqst->word1, trs_rqst->word2,
				trs_rqst->word3);
			__mlc_initiator_push(ipc, initiator, regs, TRUE);
			goto sync_again;
		}

		if (ipc->dev->mlo_unit == MLC_UNIT_MAP) {
			_mlc_halt_and_dump(dev);
		} else {
			mlc_sync_reject_aap_rqst(ipc, initiator, sync_msg,
				svc_idx, need_response);
		}
		return BCME_ERROR;
	} else if (initiator->rty.cnt > 0) {
		if (initiator->rty.cnt > initiator->rty.cnt_max) {
			initiator->rty.cnt_max = initiator->rty.cnt;
		}
		initiator->rty.cnt_tot += initiator->rty.cnt;
		initiator->rty.cnt = 0;
	}

	MLC_STATS_EXPR({
		uint32 rtt_delta;

		rtt_end = (time_us_t)OSL_SYSUPTIME_US();
		rtt_delta = rtt_end - rtt_start;
		if (rtt_delta > initiator->rtt.hwm) {
			initiator->rtt.hwm = rtt_delta;
			initiator->rtt.word0 = initiator->trs_rqst.word0;
			initiator->rtt.word1 = initiator->trs_rqst.word1;
		}
	});

	__mlc_initiator_sane(initiator, FALSE); // Sanity of mlc_sync TRS Response
	if (need_response) {
		__mlc_initiator_pull(ipc, initiator, regs);
		sync_msg->resp[0]   = initiator->trs_resp.u32[1];
		sync_msg->resp[1]   = initiator->trs_resp.u32[2];
		sync_msg->resp[2]   = initiator->trs_resp.u32[3];
	} // else application doesn't care about response trs w[1] .. w[3]

	if (initiator->trs_resp.flags & mlc_ipc_trs_fail_response_e)
	{
		if (ipc->dev->mlo_unit == MLC_UNIT_MAP) {
			MLC_ERROR((MLC_FMT
				"Failure Sync %s::%s rqst[0x%08x 0x%08x 0x%08x]\n",
				MLC_IPC_VAL, mlc_ap_name(initiator->peer_unit),
				mlc_sync_svc_name(svc_idx),
				sync_msg->rqst[0], sync_msg->rqst[1], sync_msg->rqst[2]));
			MLC_ERROR((MLC_FMT "Response TRS [0x%08x 0x%08x 0x%08x 0x%08x]\n",
				MLC_IPC_VAL, initiator->trs_resp.u32[0],
				initiator->trs_resp.u32[1], initiator->trs_resp.u32[2],
				initiator->trs_resp.u32[3]));
		}
		else {
			MLC_INFO((MLC_FMT
				"Failure Sync %s::%s rqst[0x%08x 0x%08x 0x%08x]\n",
				MLC_IPC_VAL, mlc_ap_name(initiator->peer_unit),
				mlc_sync_svc_name(svc_idx),
				sync_msg->rqst[0], sync_msg->rqst[1], sync_msg->rqst[2]));
			MLC_INFO((MLC_FMT "Response TRS [0x%08x 0x%08x 0x%08x 0x%08x]\n",
				MLC_IPC_VAL, initiator->trs_resp.u32[0],
				initiator->trs_resp.u32[1], initiator->trs_resp.u32[2],
				initiator->trs_resp.u32[3]));
		}
		return BCME_ERROR;
	}

	return BCME_OK;
} // _mlc_sync_initiator_sync

/*
 * +--------------------------------------------------------------------------+
 *
 *  Exported API: mlc_sync_done()
 *
 *  Poll for mlc_sync response for deferred services
 *
 *  A BCME_ERROR is returned if the TRS::response command word is flagged with
 *  a failure condition by the peer.
 * +--------------------------------------------------------------------------+
 */
int
mlc_sync_done(void *_dev, uint8 peer_unit)
{
	mlc_ipc_trans_t   * initiator;
	mlc_sync_defer_ctx_t * defer_ctx;
	int                 bcme;

	mlc_dev_t	  * dev	    = (mlc_dev_t *)_dev;
	mlc_ipc_t         * ipc     = &dev->ipc;
	mlc_regs_t        * regs    = dev->regs;

	if (dev->state < mlc_state_sync_e)
		return BCME_NOTREADY;

	MLC_ASSERT(peer_unit    <  dev->max_unit);
	initiator               = &ipc->initiator[peer_unit];
	defer_ctx               = &ipc->defer_ctx[peer_unit];

	if (isset(&initiator->flag, IPC_FLAG_GRP_RQST_START)) {
		return BCME_OK;
	}

	MLC_ASSERT(isset(&initiator->flag, IPC_FLAG_PEND_RESP));
	MLC_ASSERT(defer_ctx->sync_msg != NULL);

	bcme = _mlc_sync_initiator_sync(ipc, initiator, regs, defer_ctx->sync_msg,
			defer_ctx->svc_idx, defer_ctx->need_response, FALSE);

	defer_ctx->sync_msg = NULL;

	return bcme;
} // mlc_sync_done

void
mlc_sync_grp_start(void *_dev, uint8 link_map)
{
	mlc_ipc_trans_t   * initiator;
	mlc_ipc_trs_grp_t * grp_rqst;

	mlc_dev_t	  * dev	    = (mlc_dev_t *)_dev;
	mlc_ipc_t         * ipc     = &dev->ipc;
	uint8               peer_unit;

	MLC_AUDIT_DEV(dev);

	if (dev->state < mlc_state_sync_e) {
		return;
	}

	FOREACH_MLO_AP(dev, peer_unit) {
		// Exclude self
		if (peer_unit == mlo_unit(dev) || isclr(&link_map, peer_unit))
			continue;

		MLC_TRACE((MLC_FMT "Sync group start to %s\n", MLC_IPC_VAL,
			mlc_ap_name(peer_unit)));

		initiator           = &ipc->initiator[peer_unit];
		MLC_ASSERT(initiator->mlo_role  == mlc_ipc_role_initiator_e);
		MLC_ASSERT(initiator->peer_unit == peer_unit);
		MLC_ASSERT(isclr(&initiator->flag, IPC_FLAG_PEND_RESP));
		MLC_ASSERT(isclr(&initiator->flag, IPC_FLAG_GRP_RQST_START));

		grp_rqst            = &initiator->grp_rqst;
		MLC_ASSERT(grp_rqst->trs_base);

		/* Set group request start */
		grp_rqst->trs_bytes = 0;
		grp_rqst->trs_cur   = (mlc_ipc_trs_t *)(((char *)grp_rqst->trs_base) + NBU32);
		setbit(&initiator->flag, IPC_FLAG_GRP_RQST_START);
	}
} // mlc_sync_grp_start

void
mlc_sync_grp_commit(void *_dev, uint8 link_map)
{
	int                 bcme;
	uint32            * trs_bytes, total_bytes;
	mlc_ipc_trans_t   * initiator;
	mlc_ipc_trs_grp_t * grp_rqst;
	uint8               peer_unit;
	mlo_ipc_ap_t      * mlo_ipc_ap_peer;

	mlc_dev_t	  * dev	            = (mlc_dev_t *)_dev;
	mlc_ipc_t         * ipc             = &dev->ipc;

	MLC_AUDIT_DEV(dev);

	if (dev->state < mlc_state_sync_e) {
		return;
	}

	FOREACH_MLO_AP(dev, peer_unit) {
		MLC_ASSERT(peer_unit    <  dev->max_unit);

		// Exclude self
		if (peer_unit == mlo_unit(dev) || isclr(&link_map, peer_unit))
			continue;

		initiator           = &ipc->initiator[peer_unit];
		MLC_ASSERT(initiator->mlo_role  == mlc_ipc_role_initiator_e);
		MLC_ASSERT(initiator->peer_unit == peer_unit);
		MLC_ASSERT(isset(&initiator->flag, IPC_FLAG_GRP_RQST_START));

		grp_rqst            = &initiator->grp_rqst;
		MLC_TRACE((MLC_FMT "Sync group commit to %s, trs_bytes %d\n",
			MLC_IPC_VAL, mlc_ap_name(peer_unit), grp_rqst->trs_bytes));

		if (grp_rqst->trs_bytes == 0) {
			bcme = BCME_OK;
			goto done;
		}

		// Set the total trs bytes
		total_bytes         = grp_rqst->trs_bytes + NBU32;
		trs_bytes           = (uint32 *)grp_rqst->trs_base;
		*trs_bytes          = total_bytes;

		mlo_ipc_ap_peer = dev->mlo_ipc_ap_peer[peer_unit];

		bcme = mlc_access(dev, peer_unit, mlc_access_wr_e, mlc_addr_dma_e,
			mlo_ipc_ap_peer->oemem_haddr64[dev->mlo_unit],
			grp_rqst->trs_base, total_bytes);

done:
		clrbit(&initiator->flag, IPC_FLAG_GRP_RQST_START);

		if (bcme != BCME_OK) {
			MLC_ERROR((MLC_FMT "ERROR %d\n", MLC_IPC_VAL, bcme));
		}
	}
} // mlc_sync_grp_commit

/* Retrun full if it reaches to half of space
 * 1. Normally the caller do mlc_sync_grp_full check per scb.
 * 2. In the per scb operation, for example wlc_mlo_puq_update_links_metadata
 *     It iterates 8 tid to request MLC sync through group sync way.
 * 3. The group sync space is 1K bytes, it can carry (1024-4)/16 = 63 MLC sync requests
 *
 * It is safe to return full when group sync space remains 8 MLC sync request space.
 * So retrun full if it reaches to half of space.
 */
bool
mlc_sync_grp_full(void *_dev, uint8 link_map)
{
	uint8               peer_unit;
	mlc_ipc_trans_t   * initiator;
	mlc_ipc_trs_grp_t * grp_rqst;
	mlc_dev_t	  * dev	= (mlc_dev_t *)_dev;
	mlc_ipc_t         * ipc = &dev->ipc;

	if (dev->state < mlc_state_sync_e) {
		return FALSE;
	}

	FOREACH_MLO_AP(dev, peer_unit) {
		// Exclude self
		if (peer_unit == mlo_unit(dev) || isclr(&link_map, peer_unit))
			continue;

		initiator = &ipc->initiator[peer_unit];
		grp_rqst  = &initiator->grp_rqst;

		// Check if initiator has space for next TRS
		if (grp_rqst->trs_bytes >= MLC_IPC_GRP_SIZE) {
			return TRUE;
		}
	}

	return FALSE;
}

uint32
mlc_sync_grp_bytes(void *_dev, uint8 peer_unit)
{
	mlc_ipc_trans_t   * initiator;
	mlc_dev_t	  * dev = (mlc_dev_t *)_dev;
	mlc_ipc_t         * ipc = &dev->ipc;

	MLC_AUDIT_DEV(dev);

	initiator    = &ipc->initiator[peer_unit];
	MLC_ASSERT(initiator->mlo_role  == mlc_ipc_role_initiator_e);
	MLC_ASSERT(initiator->peer_unit == peer_unit);

	return initiator->grp_rqst.trs_bytes;
}

/** called on WLC_MLC_SYNC_CMD_MLO_GROUP_SYNC */
void
mlc_sync_grp_dispatch(void *_dev, uint8 peer_unit, uint32 grp_bytes)
{
	mlc_ipc_trans_t   * responder;
	mlc_ipc_trs_grp_t * grp_rqst;
	mlc_sync_svc_t      svc_idx;
	mlc_sync_msg_t      sync_msg;
	mlc_ipc_svc_t     * sync_svc;
	uint32              i, trs_cnt;

	mlc_dev_t	  * dev = (mlc_dev_t *)_dev;
	mlc_ipc_t         * ipc = &dev->ipc;

	MLC_AUDIT_DEV(dev);

	MLC_ASSERT((grp_bytes % MLC_IPC_TRS_BYTES) == 0);

	responder = &ipc->responder[peer_unit];
	MLC_ASSERT(responder != NULL);
	MLC_ASSERT(responder->mlo_role  == mlc_ipc_role_responder_e);
	MLC_ASSERT(responder->peer_unit == peer_unit);

	grp_rqst = &responder->grp_rqst;

#if !defined(DONGLEBUILD) && !defined(OSL_CACHE_COHERENT)
	/* memory is updated by peer AP, invalidate the first 4 bytes for length */
	OSL_CACHE_INV(dev->osh, grp_rqst->trs_base, NBU32);
#endif /* !DONGLEBUILD && !OSL_CACHE_COHERENT */
	grp_rqst->trs_bytes = *((uint32 *)grp_rqst->trs_base);
	grp_rqst->trs_bytes -= NBU32;
	MLC_ASSERT(grp_rqst->trs_bytes == grp_bytes);
	if ((grp_rqst->trs_bytes > MLC_IPC_GRP_SIZE) ||
		(grp_rqst->trs_bytes % MLC_IPC_TRS_BYTES)) {
		MLC_ERROR((MLC_FMT "Bad grp trs_bytes %u from %s, drop\n", MLC_IPC_VAL,
			grp_rqst->trs_bytes, mlc_ap_name(peer_unit)));
		grp_rqst->trs_bytes = 0;
		return;
	}
	trs_cnt = grp_rqst->trs_bytes / MLC_IPC_TRS_BYTES;

	setbit(&responder->flag, IPC_FLAG_GRP_RQST_START);
	grp_rqst->trs_cur   = (mlc_ipc_trs_t *)(((char *)grp_rqst->trs_base) + NBU32);
#if !defined(DONGLEBUILD) && !defined(OSL_CACHE_COHERENT)
	/* memory is updated by peer AP, invalidate the size of grouped TRS */
	OSL_CACHE_INV(dev->osh, grp_rqst->trs_cur, grp_rqst->trs_bytes);
#endif /* !DONGLEBUILD && !OSL_CACHE_COHERENT */
	for (i = 0; i < trs_cnt; i++) {
		if ((grp_rqst->trs_cur->cmd < mlc_ipc_trs_cmd_software_e) ||
		    (grp_rqst->trs_cur->cmd >= (mlc_ipc_trs_cmd_software_e + MLC_SYNC_SVC_MAX))) {
			MLC_ERROR((MLC_FMT "cmd%02d: from %s bad cmd 0x%x, skip\n",
				MLC_IPC_VAL, i, mlc_ap_name(peer_unit),
				grp_rqst->trs_cur->cmd));
			grp_rqst->trs_cur++;
			continue;
		}
		svc_idx             = grp_rqst->trs_cur->cmd - mlc_ipc_trs_cmd_software_e;
		sync_svc            = &ipc->svc[svc_idx];

		sync_msg.rqst[0]    = grp_rqst->trs_cur->word1;
		sync_msg.rqst[1]    = grp_rqst->trs_cur->word2;
		sync_msg.rqst[2]    = grp_rqst->trs_cur->word3;

		/* cbfunc() calls eg wlc_mlc_sync_svc_cb() */
		MLC_TRACE(("\t" MLC_FMT "cmd%02d: from %s svc %s w1[0x%08x] w2[0x%08x]\n",
			MLC_IPC_VAL, i, mlc_ap_name(peer_unit), mlc_sync_svc_name(svc_idx),
			sync_msg.rqst[0], sync_msg.rqst[1]));

		sync_svc->cbfunc(peer_unit, svc_idx, sync_svc->cbdata, &sync_msg);

		// No individual response for the group sync commands.

		grp_rqst->trs_cur++;
	}
	clrbit(&responder->flag, IPC_FLAG_GRP_RQST_START);
	MLC_TRACE((MLC_FMT "Process total %d TRS from %s\n", MLC_IPC_VAL,
		trs_cnt, mlc_ap_name(peer_unit)));
}

bool
mlc_sync_is_grp_start(void *_dev, uint8 peer_unit, bool initiator)
{
	mlc_dev_t	  * dev	    = (mlc_dev_t *)_dev;
	mlc_ipc_t         * ipc     = &dev->ipc;
	mlc_ipc_trans_t   * trans;
	MLC_ASSERT(peer_unit    <  dev->max_unit);
	if (initiator)
		trans = &ipc->initiator[peer_unit];
	else
		trans = &ipc->responder[peer_unit];
	return isset(&trans->flag, IPC_FLAG_GRP_RQST_START);
} // mlc_sync_is_grp_start

void
mlc_ipc_set_sync_grp_full_cb(void *_dev, mlc_ipc_sync_grp_full_cb_fn sync_grp_full_cb,
	void *ctx)
{
	mlc_dev_t	  * dev	    = (mlc_dev_t *)_dev;
	mlc_ipc_t         * ipc     = &dev->ipc;

	ASSERT((ipc->wlc_ctx == NULL) || (ipc->wlc_ctx == ctx));
	ipc->sync_grp_full_cb = sync_grp_full_cb;
	ipc->wlc_ctx = ctx;
}

int
mlc_ipc_svc_queue_avail(void *_dev, mlc_sync_mode_t sync_mode)

{
	int                   queue_idx;
	int                   avail = 0;
	mlc_dev_t	    * dev   = (mlc_dev_t *)_dev;
	mlc_ipc_svc_queue_t * svc_queue;

	if (dev && (sync_mode == mlc_sync_mode_dpc_e || sync_mode == mlc_sync_mode_evt_e)) {
		MLC_ASSERT(sync_mode >= mlc_sync_mode_dpc_e);
		queue_idx = sync_mode - mlc_sync_mode_dpc_e;
		MLC_ASSERT(queue_idx < MLC_SYNC_SVC_QUEUE_MAX);
		svc_queue = &dev->ipc.svc_queue[queue_idx];
		avail = bcm_ring_cons_avail(&svc_queue->ring, svc_queue->depth);
	}

	return avail;
} // mlc_ipc_svc_queue_avail

#if defined(MLC_TEST_BUILD)

char * mlc_ipc_test_mem;

void
mlc_ipc_test(mlc_ipc_t * ipc, uint32 mlo_bitmap, int argc, char *argv[])
{
	char  * p;
	int     i, peer_unit, _line_;
	mlc_access_op_t	    access_op;
	mlc_access_addr_t   addr_type;
	haddr64_t           peer_haddr64;
	uint64              haddr_u64;
	uint32              op_param = 0U; // poll mask or xfer_len
	mlc_dev_t         * dev = MLC_DEV(ipc); // ipc->dev

	MLC_PRINT(MLC_FMT "mlc_ipc_test mlo_bitmap 0x%08x argc %u\n",
		MLC_IPC_VAL, mlo_bitmap, argc);

#define GOTO_MLC_IPC_TEST_INVALID \
	{ _line_ = __LINE__; goto mlc_ipc_test_invalid; }

	if (argc == 0) GOTO_MLC_IPC_TEST_INVALID

	/* -t init [<char|word> <val> <cnt>] */
	p = argv[0];
	if (!strcmp(p, "init")) // Initialize the global mlc_ipc_test_mem
	{
		if (argc < 4) { /* -t init */
			printf("\tMLC IPC TEST init\n");
			memset(mlc_ipc_test_mem, 0, MLC_ACCESS_DMA_MAX);
			printf("\tMLC IPC TEST DONE: memset %p val %u cnt %u\n",
				mlc_ipc_test_mem, 0, MLC_ACCESS_DMA_MAX);
		} else {        /* -t init <char|word> <val> <cnt> */
			int val = bcm_strtoul(argv[2], NULL, 0); /* <val> */
			int cnt = bcm_strtoul(argv[3], NULL, 0); /* <cnt> */
			p = argv[1];                             /* <char|word> */
			printf("\tMLC IPC TEST init: %s val 0x%08x cnt %u\n", p, val, cnt);
			if (!strcmp(p, "char")) {                /* <char> */
				cnt = LIMIT_TO_MAX(cnt, MLC_ACCESS_DMA_MAX);
				memset(mlc_ipc_test_mem, val, cnt);
				printf("\tMLC IPC TEST DONE: memset %p val %u cnt %u\n",
					mlc_ipc_test_mem, val, cnt);
			} else if (!strcmp(p, "word")) {         /* <word> */
				int *u = (int*)mlc_ipc_test_mem;
				cnt = LIMIT_TO_MAX(cnt, (MLC_ACCESS_DMA_MAX / sizeof(uint32)));
				for (i = 0; i < cnt; ++i) {
					*(u + i) = val;
				}
				printf("\tMLC IPC TEST DONE: wordset %p val 0x%08x cnt %u\n",
					u, val, cnt);
			} else GOTO_MLC_IPC_TEST_INVALID
		}
		return;
	}

	/* -t access <[0..3]|rd|wr|pz|pl> <[0..3]|reg|mem|dma|tbl> <peer_addr> [op_param] */
	else if (!strcmp(p, "access"))
	{
		p = argv[1]; /* <[0..3]|rd|wr|pz|pl> */
		if      (bcm_isdigit(*p))   access_op = bcm_strtoul(p, NULL, 0);
		else if (!strcmp(p, "rd"))  access_op = mlc_access_rd_e; // 0
		else if (!strcmp(p, "wr"))  access_op = mlc_access_wr_e; // 1
		else if (!strcmp(p, "pz"))  access_op = mlc_access_pz_e; // 2
		else if (!strcmp(p, "pl"))  access_op = mlc_access_pl_e; // 3
		else GOTO_MLC_IPC_TEST_INVALID

		if      (access_op  >= mlc_access_op_max_e)
			GOTO_MLC_IPC_TEST_INVALID
		else if ((access_op >= mlc_access_pz_e) && (argc < 5))
			GOTO_MLC_IPC_TEST_INVALID

		p = argv[2]; /* <[0..3]|reg|mem|dma|tbl> */
		if      (bcm_isdigit(*p))   addr_type = bcm_strtoul(p, NULL, 0);
		else if (!strcmp(p, "reg")) addr_type = mlc_addr_reg_e; // 0
		else if (!strcmp(p, "mem")) addr_type = mlc_addr_mem_e; // 1
		else if (!strcmp(p, "dma")) addr_type = mlc_addr_dma_e; // 2
		else if (!strcmp(p, "tbl")) addr_type = mlc_addr_tbl_e; // 3
		else GOTO_MLC_IPC_TEST_INVALID

		if      (addr_type  >= mlc_addr_type_max_e)
			GOTO_MLC_IPC_TEST_INVALID
		else if ((addr_type >= mlc_addr_dma_e) && (argc < 5))
			GOTO_MLC_IPC_TEST_INVALID

		p = argv[3];
		haddr_u64 = bcm_strtoull(p, NULL, 0);
		HADDR64_FROM_U64(peer_haddr64, haddr_u64);

		if (argc >= 5) {
			p = argv[4];
			op_param = bcm_strtoul(p, NULL, 0);
		}

		clrbit(&mlo_bitmap, mlo_unit(ipc->dev)); // exclude self

		for (peer_unit = 0; peer_unit < dev->max_unit; ++peer_unit)
		{
			if (isset(&mlo_bitmap, peer_unit))
			{
				int bcme = BCME_OK;
				printf("\tMLC IPC TEST ACCESS: %s %s %s addr: "
					"peer" HADDR64_FMT " self %p[0x%08x...] param 0x%08x\n",
					mlc_ap_name(peer_unit), _mlc_access_op_name(access_op),
					_mlc_addr_type_name(addr_type), HADDR64_VAL(peer_haddr64),
					mlc_ipc_test_mem, *((uint32*)mlc_ipc_test_mem), op_param);
				bcme = mlc_access(ipc->dev, peer_unit, access_op, addr_type,
				                  peer_haddr64, mlc_ipc_test_mem, op_param);
				printf("\tMLC IPC TEST DONE<%s>, self %p[0x%08x]\n",
					bcme ? "FAILURE" : "SUCCESS",
					mlc_ipc_test_mem, *((uint32*)mlc_ipc_test_mem));
			}
		}

	}

	/* -t sync <need_response=[0,1]> <svc_idx> [op_param] */
	/* -t sync 0 1 <s2s_bitmap> <h2s_bitmap> <ipc_bitmap> */
	/* -t sync 1 5 1 0x12345678 0xabcd1234 */
	else if (!strcmp(p, "sync"))
	{
		uint32 need_response, svc_idx;
		mlc_sync_msg_t sync_msg;

		if (argc < 3) GOTO_MLC_IPC_TEST_INVALID
		memset(&sync_msg, 0, sizeof(sync_msg));

		need_response = bcm_strtoul(argv[1], NULL, 0);
		if (need_response > 1) GOTO_MLC_IPC_TEST_INVALID
		svc_idx = bcm_strtoul(argv[2], NULL, 0);
		if (svc_idx >= mlc_sync_svc_max_e) GOTO_MLC_IPC_TEST_INVALID
		if (svc_idx == mlc_sync_svc_dump_e) {
			sync_msg.rqst[0] = sync_msg.rqst[1] = sync_msg.rqst[2] = ~0U;
		} else if (svc_idx == mlc_sync_svc_urpc_e) {
			sync_msg.rqst[0] = 0x12345677; // INCR   0x12345678
			sync_msg.rqst[1] = 0x78563412; // SWAP32 0x12345678
			sync_msg.rqst[2] = 0x56781234; // SWAP16 0x12345678
		}
		if (argc >= 4) sync_msg.rqst[0] = bcm_strtoul(argv[3], NULL, 0);
		if (argc >= 5) sync_msg.rqst[1] = bcm_strtoul(argv[4], NULL, 0);
		if (argc >= 6) sync_msg.rqst[2] = bcm_strtoul(argv[5], NULL, 0);

		clrbit(&mlo_bitmap, mlo_unit(ipc->dev)); // exclude self

		for (peer_unit = 0; peer_unit < dev->max_unit; ++peer_unit)
		{
			if (isset(&mlo_bitmap, peer_unit))
			{
				int bcme = BCME_OK;
				printf("\tMLC IPC TEST SYNC: %s %s %s 0x%08x 0x%08x 0x%08x\n",
					mlc_ap_name(peer_unit),
					(need_response) ? "NEED_RESP" : "DONT_CARE",
					mlc_sync_svc_name(svc_idx),
					sync_msg.rqst[0], sync_msg.rqst[1], sync_msg.rqst[2]);
				bcme = mlc_sync(ipc->dev, peer_unit, svc_idx, mlc_sync_mode_isr_e,
					&sync_msg, need_response, FALSE);
				printf("\tMLC IPC TEST DONE<%s> Resp[0x%08x 0x%08x 0x%08x]\n",
					bcme ? "FAILURE" : "SUCCESS",
					sync_msg.resp[0], sync_msg.resp[1], sync_msg.resp[2]);

			}
		}
	} // sync

	return;

mlc_ipc_test_invalid:
	BCM_REFERENCE(_line_);
	MLC_PRINT(MLC_FMT "mlc_ipc_test_mem %p\n", MLC_IPC_VAL, mlc_ipc_test_mem);
	MLC_ERROR((MLC_FMT "%d. Invalid arguments!\n", MLC_IPC_VAL, _line_));
} // mlc_ipc_test

static int
_mlc_svc_test_cb(uint8 rqst_unit, mlc_sync_svc_t svc_idx,
             void * svc_cbdata, mlc_sync_msg_t *sync_msg)
{
	mlc_ipc_t * ipc     = (mlc_ipc_t *)svc_cbdata;

	MLC_STATS_EXPR(ipc->svc[svc_idx].stats.exec_cnt++);

	MLC_PRINT("mlc_sync %d->%d rqst[0x%08x 0x%08x 0x%08x]\n",
		rqst_unit, mlo_unit(ipc->dev),
		sync_msg->rqst[0], sync_msg->rqst[1], sync_msg->rqst[2]);
	sync_msg->resp[0] = sync_msg->rqst[0] + 1;
	sync_msg->resp[1] = BCMSWAP32(sync_msg->rqst[1]);
	sync_msg->resp[2] = BCMSWAP32BY16(sync_msg->rqst[2]);

	return BCME_OK;
} // _mlc_svc_test_cb

int
BCMATTACHFN(mlc_ipc_test_attach)(mlc_dev_t * dev, mlc_ipc_t * ipc)
{
	int bcme;
	mlc_ipc_test_mem = MALLOCZ(dev->osh, MLC_ACCESS_DMA_MAX);
	if (mlc_ipc_test_mem == NULL) {
		MLC_ERROR((MLC_FMT "malloc mlc_ipc_test_mem, size %u failure\n",
		           MLC_IPC_VAL, MLC_ACCESS_DMA_MAX));
		return BCME_NOMEM;
	}

	memset(mlc_ipc_test_mem, ~0, MLC_ACCESS_DMA_MAX);
	MLC_PRINT("=== mlc_ipc_test_mem %p ===\n", mlc_ipc_test_mem);

	bcme = mlc_sync_svc_config(dev, mlc_sync_svc_urpc_e, _mlc_svc_test_cb, ipc);
	MLC_PRINT("=== mlc_svc_test registered %d %s ===\n",
		mlc_sync_svc_urpc_e, (bcme == BCME_OK) ? "SUCCESS" : "FAILURE");

	return BCME_OK;
} // mlc_ipc_test_attach

#endif /* MLC_TEST_BUILD */
