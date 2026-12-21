/*
 * HWSPC Linux OS layer routines.
 *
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
#ifdef HWSPC_DUMP
#include <linux/wkbuff.h>
#endif /* HWSPC_DUMP */
#include <hwspc_lib.h>

#if defined(HWSPC_DUMP)
/* Dump WKB packet context
 * - Equivalent of wkb_dump() but with bcm_bprintf support
 */
static inline void
__hwspc_dump_wkb(void *pkt, struct bcmstrbuf *b)
{
	uint8 *tmp_ptr;
	int i;

	HWSPC_BPRINT(b, "PKT: %p size: %zu bytes\n", pkt, sizeof(wkbuff_t));

	/* CTRLSW SUBSECTION - 32 Bytes */
	HWSPC_BPRINT(b, "--- CTRLSW 32 bytes: ---\n");
	HWSPC_BPRINT(b, "\tnext          : 0x%p\n", PKTNEXT(OSH_NULL, pkt));
	HWSPC_BPRINT(b, "\tlink          : 0x%p\n", PKTLINK(pkt));
	HWSPC_BPRINT(b, "\tdata          : 0x%p\n", PKTDATA(OSH_NULL, pkt));
	HWSPC_BPRINT(b, "\tsubunit       : %u\n", PKTIFINDEX(OSH_NULL, pkt));
	HWSPC_BPRINT(b, "\tprio          : %u\n", PKTPRIO(pkt));
	HWSPC_BPRINT(b, "\tflags         : spc [%u] se [%u]\n",
		PKTISSPC(OSH_NULL, pkt), WKB_GET_SE(PNBUFF_2_WKBUFF(pkt)));
	HWSPC_BPRINT(b, "\tlen           : %u\n", PKTLEN(OSH_NULL, pkt));
	HWSPC_BPRINT(b, "\tfrag_num      : %u\n", PKTSEGCNT(OSH_NULL, pkt));
	HWSPC_BPRINT(b, "\tfrag_totlen   : %u\n", PKTFRAGTOTLEN(OSH_NULL, pkt));

	/* CTRLHW SUBSECTION - 16 Bytes */
	// Dumped by the caller of this function

	/* FRAGMEM and FRAGIDS SECTIONS - 96 + 32 Bytes */
	HWSPC_BPRINT(b, "\n--- FRAGMEM 96 bytes and FRAGIDS 32 bytes: ---\n");
	for (i = LB_FRAG1; i < PKTFRAGCNT(OSH_NULL, pkt); i++) {
		HWSPC_BPRINT(b, "\tfrag[%d] : key16: "WKB_DB_KEY_FMT " len %u db_id 0x%x\n",
			WLIDX2WKBIDX(i), WKB_DB_KEY_VAL(PKTFRAGKEY(pkt, i)),
			PKTFRAGLEN(OSH_NULL, pkt, i), PKTHOSTPKTID(pkt, i));
		HWSPC_BPRINT(b , "\t\t  data 0x%p db_addr 0x%p\n",
			PKTFRAGDATA(OSH_NULL, pkt, i), PKTFRAGDBADDR(pkt, i));
	}

	/* EXTNSW SECTION - 64 Bytes */
	HWSPC_BPRINT(b, "\n--- EXTNSW 64 bytes: ---\n");
	tmp_ptr = (uint8 *)NBUFF_WKB_EXTNWL(pkt);
	for (i = 0; i < WKB_EXTNSW_BYTES; i++) {
		if (i % 16 == 0) HWSPC_BPRINT(b, "\n      [%02d-%02d]: ", i, i+15);
		HWSPC_BPRINT(b, "%02x ", tmp_ptr[i]);
	}
	HWSPC_BPRINT(b, "\n");

	/* EXTNLX SECTION - 16 Bytes */
	tmp_ptr = (uint8 *)NBUFF_WKB_EXTNLX(pkt);
	HWSPC_BPRINT(b, "\n--- EXTNLX 16 bytes: ---\n");
	for (i = 0; i < WKB_EXTNLX_BYTES; i++) {
		if (i % 16 == 0) HWSPC_BPRINT(b, "\n      [%02d-%02d]: ", i, i+15);
		HWSPC_BPRINT(b, "%02x ", tmp_ptr[i]);
	}
	HWSPC_BPRINT(b, "\n");

} /* __hwspc_dump_wkb() */

void
hwspc_rxdata_dump_wkb(void *pkt, struct bcmstrbuf *b)
{
	hwspc_wkb_ctrlhw_t *ctrlhw;

	HWSPC_BPRINT(b, "=== WKBUFF_T STRUCTURE DUMP: RXDATA ===\n");

	if (pkt == NULL) {
		HWSPC_BPRINT(b, "wkbuff_t: NULL pointer\n");
		goto done;
	}

	__hwspc_dump_wkb(pkt, b);

	HWSPC_BPRINT(b, "\n--- CTRLHW 16 bytes: RXDATA ---\n");
	ctrlhw = HWSPC_WKB_CTRLHW(pkt);
	HWSPC_BPRINT(b, "\tfiltermap_or32     : 0x%08x\n", ctrlhw->rxfifo.filtermap_or32);
	HWSPC_BPRINT(b, "\tpktclass_or16      : 0x%04x\n", ctrlhw->rxfifo.pktclass_or16);
	HWSPC_BPRINT(b, "\terrflags_idx16     : 0x%04x\n", ctrlhw->rxfifo.errflags_idx16);
	HWSPC_BPRINT(b, "\trxstatus_mrxs0     : 0x%04x (WLAN flow info)\n",
		ctrlhw->rxfifo.rxstatus_mrxs0);
	HWSPC_BPRINT(b, "\tucstatus_mrxs1     : 0x%04x (WLAN flow info)\n",
		ctrlhw->rxfifo.ucstatus_mrxs1);
	HWSPC_BPRINT(b, "\tucstatus_mrxs2     : 0x%04x (WLAN flow info)\n",
		ctrlhw->rxfifo.ucstatus_mrxs2);
	HWSPC_BPRINT(b, "\tucstatus_mrxs3     : 0x%04x (WLAN flow info)\n",
		ctrlhw->rxfifo.ucstatus_mrxs3);

done:
	HWSPC_BPRINT(b, "\n=== END WKBUFF_T DUMP ===\n\n");
} /* hwspc_rxdata_dump_wkb() */

void
hwspc_txpost_dump_wkb(void *pkt, struct bcmstrbuf *b)
{
	hwspc_wkb_ctrlhw_t *ctrlhw;

	HWSPC_BPRINT(b, "=== WKBUFF_T STRUCTURE DUMP: TXPOST ===\n");

	if (pkt == NULL) {
		HWSPC_BPRINT(b, "wkbuff_t: NULL pointer\n");
		goto done;
	}

	__hwspc_dump_wkb(pkt, b);

	HWSPC_BPRINT(b, "\n--- CTRLHW 16 bytes: TXPOST ---\n");
	ctrlhw = HWSPC_WKB_CTRLHW(pkt);
	HWSPC_BPRINT(b, "\tmeta_data          : 0x%04x\n", ctrlhw->txpost.meta_data);
	HWSPC_BPRINT(b, "\tflowring_rdidx     : 0x%04x\n", ctrlhw->txpost.flowring_rdidx);
	HWSPC_BPRINT(b, "\tetype_match_bmap32 : 0x%08x\n", ctrlhw->txpost.etype_match_bmap32);
	HWSPC_BPRINT(b, "\tflowid_info        : 0x%08x\n", ctrlhw->txpost.flowid_info);
	HWSPC_BPRINT(b, "\tspecial_bmap8      : 0x%02x\n", ctrlhw->txpost.special_bmap8);
	HWSPC_BPRINT(b, "\thw_misc[3]         : 0x%08x\n", ctrlhw->hw_misc[3]);

done:
	HWSPC_BPRINT(b, "\n=== END WKBUFF_T DUMP ===\n\n");
} /* hwspc_txpost_dump_wkb() */

void
hwspc_txfifo_dump_wkb(void *pkt, struct bcmstrbuf *b)
{
	hwspc_wkb_ctrlhw_t *ctrlhw;

	HWSPC_BPRINT(b, "=== WKBUFF_T STRUCTURE DUMP: TXFIFO ===\n");

	if (pkt == NULL) {
		HWSPC_BPRINT(b, "wkbuff_t: NULL pointer\n");
		goto done;
	}

	__hwspc_dump_wkb(pkt, b);

	HWSPC_BPRINT(b, "---\nCTRLHW 16 bytes: TXFIFO ---\n");
	ctrlhw = HWSPC_WKB_CTRLHW(pkt);
	HWSPC_BPRINT(b, "\tnum_desc           : 0x%02x\n", ctrlhw->txfifo.num_desc);
	HWSPC_BPRINT(b, "\tLLCSNAP_ins_flags  : 0x%02x\n", ctrlhw->txfifo.LLCSNAP_ins_flags);
	HWSPC_BPRINT(b, "\tamsdu_total_len    : 0x%04x\n", ctrlhw->txfifo.amsdu_total_len);
	HWSPC_BPRINT(b, "\ttxdma_flags        : 0x%08x\n", ctrlhw->txfifo.txdma_flags);
	HWSPC_BPRINT(b, "\thw_misc_2          : 0x%08x\n", ctrlhw->txfifo.hw_misc_2);
	HWSPC_BPRINT(b, "\thw_misc_3          : 0x%08x\n", ctrlhw->txfifo.hw_misc_3);

done:
	HWSPC_BPRINT(b, "\n=== END WKBUFF_T DUMP ===\n\n");
} /* hwspc_txpost_dump_wkb() */

void
hwspc_pkt_dump(int module_id, void *pkt, struct bcmstrbuf *b,
	const char *title, uint32 pkt_index, bool one_shot, bool raw)
{
	void *ldr_wkb, *fte_wkb;
	void (*dump_wkb)(void *pkt, struct bcmstrbuf *b);

	switch (module_id) {
	case HWSPC_RXPOST_ID:
	case HWSPC_RXFILL_ID:
	case HWSPC_RXDATA_ID:
	case HWSPC_RXCPLE_ID:
		dump_wkb = hwspc_rxdata_dump_wkb;
		break;
	case HWSPC_TXPOST_ID:
		dump_wkb = hwspc_txpost_dump_wkb;
		break;
	case HWSPC_TXFIFO_ID:
		dump_wkb = hwspc_txfifo_dump_wkb;
		break;
	default:
		dump_wkb = NULL;
		break;
	}

	if (dump_wkb == NULL) {
		HWSPC_BPRINT(b, "hwspc_pkt_dump: module_id<%d> is not supported\n", module_id);
		return;
	}

	ldr_wkb = pkt;
	while (ldr_wkb) {
		fte_wkb = ldr_wkb;
		while (fte_wkb) {
			HWSPC_BPRINT(b, "fte_wkb: %p\n", fte_wkb);
			dump_wkb(fte_wkb, b);
			/* Raw dump if need. */
			if (raw) {
				prhex(title, (uint8 *)fte_wkb, WKB_CTXT_BYTES);
			}
			fte_wkb = PKTNEXT(OSH_NULL, fte_wkb);
			//if (one_shot)
			//	break;
		}
		if (one_shot)
			break;
		ldr_wkb = PKTLINK(ldr_wkb);
		fte_wkb = ldr_wkb;
	}
}

#endif /* HWSPC_DUMP */
