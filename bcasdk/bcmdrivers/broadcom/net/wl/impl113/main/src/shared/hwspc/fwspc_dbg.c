/*
 * FWSPC (Firmware SPC) TXPOST offload  debug / dump support.
 *
 * Implements the "wl dump fwspc" handler and its registration. Kept
 * separate from fwspc_d3.c so the datapath stays free of debug clutter.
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
 * $Id: $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 */

#include <typedefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <fwspc.h>
#include <wlc.h>
#include <wlc_dump.h>
#include <wl_npo_ipc.h>

/* Print each currently-pending (requested, not yet drained) trans_ctx entry. */
static void
fwspc_wl_dump_trans_ctx(fwspc_dev_t *dev, struct bcmstrbuf *b)
{
	int j;
	bool hdr = FALSE;

	for (j = 0; j < FWSPC_TRANS_CTX_MAX; j++) {
		fwspc_txpost_trans_ctx_t *tctx = &dev->trans_ctx[j];

		if (!tctx->valid)
			continue;

		if (!hdr) {
			bcm_bprintf(b, "outstanding trans_ctx:\n");
			bcm_bprintf(b, "%-10s %-10s %-14s\n",
				"trans_id", "fifo_id", "flow_id(dest)");
			hdr = TRUE;
		}

		bcm_bprintf(b, "%-10d %-10u %-14u\n",
			j, tctx->fifo_id, tctx->flow_id);
	}

	if (!hdr) {
		bcm_bprintf(b, "outstanding trans_ctx: none\n");
	}
}

/* wl dump fwspc */
static int
fwspc_wl_dump(void *ctx, struct bcmstrbuf *b)
{
	fwspc_dev_t *dev = (fwspc_dev_t *)ctx;
	char *args;
	bool dump_ctx = FALSE;
	bool dump_down = FALSE;

	if (dev == NULL)
		return BCME_OK;

	args = dev->wlc->dump_args;
	while (args && *args) {
		if (!strncmp(args, "-c", 2)) {
			dump_ctx = TRUE;
			args += 2;
			continue;
		}
		if (!strncmp(args, "-d", 2)) {
			dump_down = TRUE;
			args += 2;
			continue;
		}
		if (!strncmp(args, " ", 1)) {
			break;
		}
		args++;
	}

	bcm_bprintf(b, "FWSPC radio %u  state %s  fw_caps 0x%x\n",
		dev->radio_idx, dev->inited ? "linked" : "down", dev->fw_caps);

	/* Which backend actually owns each D3 block right now. A block reads
	 * HWSPC/SOUP either because the backend withheld its fw_caps bit (see
	 * NPO_FWSPC_ADVERTISED_CAPS in wl_npo_ipc.c) or because linking failed.
	 */
	bcm_bprintf(b, "owner:  blk3a TXPOST=%s  blk4b TXCPLE=%s  "
		"blk2b RXCPLE=%s\n",
		FWSPC_TXPOST_ENAB(dev->wlc->pub) ? "N/W Processor" : "HWSPC/SOUP",
		FWSPC_TXCPLE_ENAB(dev->wlc->pub) ? "N/W Processor" : "HWSPC/SOUP",
		FWSPC_RXCPLE_ENAB(dev->wlc->pub) ? "N/W Processor" : "HWSPC/SOUP");

	/* NPO-layer Runner response ISR/worklet dispatch counts, plus Runner's
	 * own fwspc_stat SRAM counters (in_pdu/in_sdu/... - incremented by
	 * Runner while processing SPC_IN/SPC_OUT, independent of anything the
	 * host itself observed).
	 *
	 * worklet should track isr 1:1 (isr always schedules it); if isr keeps
	 * climbing while spc_in_resp below does not, drain is running but
	 * finding nothing - check trans_id/EOT plumbing. If isr itself is
	 * stuck, the interrupt registered in wl_npo_fwspc_radio_register()
	 * isn't firing at all.
	 *
	 * runner.in_pdu vs. the host's own spc_in_rqst below isolates which
	 * side of the request/response hand-off a discrepancy is on: if
	 * in_pdu tracks spc_in_rqst while spc_in_resp stays 0, Runner is
	 * processing every request and the fault is in the response ring's
	 * write-to-host-visibility path, not request processing.
	 *
	 * Runner-only: Crossbow has no SRAM fwspc_stat block or NPO ISR/worklet
	 * dispatch to report here (wl_npo_fwspc_dbg_stats_get() is a zeroing
	 * stub on Crossbow), so skip the block entirely rather than print
	 * misleading all-zero counters.
	 */
#if !IS_ENABLED(CONFIG_BCM_DHD_CROSSBOW)
	{
		fwspc_dbg_stats_t stats;

		wl_npo_fwspc_dbg_stats_get(dev->wl, &stats);
		bcm_bprintf(b, "npo:    fwspc_isr %u  fwspc_worklet %u\n",
			stats.isr_count, stats.worklet_count);
		bcm_bprintf(b, "runner: in_pdu %u  in_sdu %u  in_octet %u  "
			"out_pdu %u  out_sdu %u\n",
			stats.in_pdu, stats.in_sdu, stats.in_octet,
			stats.out_pdu, stats.out_sdu);
		bcm_bprintf(b, "runner: in_ring_full %u  out_ring_full %u  "
			"in_blocked %u  out_blocked %u\n",
			stats.in_ring_full, stats.out_ring_full,
			stats.in_blocked, stats.out_blocked);
		bcm_bprintf(b, "runner: err_cnf_full %u  frag_ovfl %u  "
			"err_link_null %u  next_nonzero %u\n",
			stats.err_cnf_full, stats.frag_ovfl,
			stats.err_link_null, stats.next_nonzero);
	}
#endif /* !CONFIG_BCM_DHD_CROSSBOW */

	bcm_bprintf(b, "%-12s %-12s %-12s %-12s\n",
		"spc_in_rqst", "spc_in_resp", "wkb_pdus", "drain");
	bcm_bprintf(b, "%-12u %-12u %-12u %-12u\n",
		dev->tx_post_rqst, dev->tx_post_resp, dev->tx_post_wkb_count,
		dev->tx_post_drain);

	/* Drain-side accounting. resp_no_ctx and resp_null_pkt should stay 0 in
	 * a healthy run; non-zero indicates the response could not be matched to
	 * a request (sendup would use the wrong flowring) or the pktlist
	 * head/tail PA failed PA->VA conversion.
	 */
	bcm_bprintf(b, "%-12s %-12s %-12s %-12s\n",
		"sendup", "eot", "no_ctx", "null_pkt");
	bcm_bprintf(b, "%-12u %-12u %-12u %-12u\n",
		dev->tx_post_sendup, dev->tx_post_eot,
		dev->tx_post_resp_no_ctx, dev->tx_post_resp_null_pkt);

	/* TXCPLE (block 4b) recycle and RXCPLE (block 2b) completion paths.
	 * fail/resched should stay low in a healthy run; persistent non-zero
	 * means the backend's SPC_OUT request ring is backpressuring.
	 */
	bcm_bprintf(b, "%-8s %-12s %-12s %-12s %-12s\n",
		"blk", "cple_pkt", "cple_rqst", "cple_resch", "cple_fail");
	bcm_bprintf(b, "%-8s %-12u %-12u %-12u %-12u\n", "4b/tx",
		dev->tx_cple_pkt, dev->tx_cple_rqst,
		dev->tx_cple_resched, dev->tx_cple_fail);
	bcm_bprintf(b, "%-8s %-12u %-12u %-12u %-12u\n", "2b/rx",
		dev->rx_cple_pkt, dev->rx_cple_rqst,
		dev->rx_cple_resched, dev->rx_cple_fail);

	/* Live/peak count of pending (requested, not yet drained) trans_ctx
	 * entries.
	 */
	bcm_bprintf(b, "%-12s %-12s\n", "outstanding", "hwm");
	bcm_bprintf(b, "%-12u %-12u\n",
		dev->tx_post_pending, dev->tx_post_pending_hwm);

	/* fwspc_txpost_drain_and_recycle (wlc_down) stats. timeout should stay
	 * 0; non-zero means the NP didn't answer every outstanding request
	 * within FWSPC_DOWN_DRAIN_TIMEOUT_US.
	 */
	if (dump_down) {
		bcm_bprintf(b, "%-12s %-12s %-12s %-12s\n",
			"down_calls", "down_outstd", "down_tmo", "last_wait_us");
		bcm_bprintf(b, "%-12u %-12u %-12u %-12u\n",
			dev->down_drain_calls, dev->down_drain_outstanding,
			dev->down_drain_timeout, dev->down_drain_last_waited);
	}

	if (dump_ctx) {
		fwspc_wl_dump_trans_ctx(dev, b);
	}

	return BCME_OK;
}

static int
fwspc_wl_dump_clear(void *ctx)
{
	fwspc_dev_t *dev = (fwspc_dev_t *)ctx;

	if (dev == NULL)
		return BCME_OK;

	dev->tx_post_rqst = 0;
	dev->tx_post_resp = 0;
	dev->tx_post_wkb_count = 0;
	dev->tx_post_resp_no_ctx = 0;
	dev->tx_post_resp_null_pkt = 0;
	dev->tx_post_sendup = 0;
	dev->tx_post_eot = 0;
	dev->tx_post_drain = 0;
	/* tx_post_pending is a live gauge, not a cumulative counter - leave it
	 * alone. Just rebase the high-water mark to the current level.
	 */
	dev->tx_post_pending_hwm = dev->tx_post_pending;
	dev->down_drain_calls = 0;
	dev->down_drain_outstanding = 0;
	dev->down_drain_timeout = 0;
	dev->down_drain_last_waited = 0;
	dev->tx_cple_pkt = 0;
	dev->tx_cple_rqst = 0;
	dev->tx_cple_resched = 0;
	dev->tx_cple_fail = 0;
	dev->rx_cple_pkt = 0;
	dev->rx_cple_rqst = 0;
	dev->rx_cple_resched = 0;
	dev->rx_cple_fail = 0;

	return BCME_OK;
}

void
fwspc_dump_register(fwspc_dev_t *dev)
{
	wlc_dump_add_fns(dev->wlc, "fwspc", fwspc_wl_dump, fwspc_wl_dump_clear, dev);
}
