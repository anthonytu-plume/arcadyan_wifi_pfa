/*
 * +--------------------------------------------------------------------------+
 * HWSPC Audit Public API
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
 * $Id$
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 *
 * Declarations for the HWSPC audit and debug dump helpers implemented in
 * hwspc_audit.c.  These are available only when HWSPC_AUDIT is defined
 * +--------------------------------------------------------------------------+
 */

#ifndef _HWSPC_AUDIT_H_
#define _HWSPC_AUDIT_H_

#include <hwspc_lib.h>

#ifdef HWSPC_AUDIT

/* Audit level bit definitions */
#define HWSPC_AUDIT_WKBLIST			(1 << 0)
#define HWSPC_AUDIT_DBG_RXDATA			(1 << 1)
#define HWSPC_AUDIT_DBG_RXCPLE			(1 << 2)
#define HWSPC_AUDIT_DBG_TXPOST			(1 << 3)
#define HWSPC_AUDIT_DBG_TXFIFO			(1 << 4)
#define HWSPC_AUDIT_DBG_TXCPLE			(1 << 5)
#define HWSPC_AUDIT_DBG_RXCPLE_NOCOMMIT		(1 << 6)
#define HWSPC_AUDIT_DBG_TXCPLE_NOCOMMIT		(1 << 7)
#define HWSPC_AUDIT_DBG_WKBLIST			(1 << 8)
#define HWSPC_AUDIT_DBG_RPH			(1 << 9)
#define HWSPC_AUDIT_DBG_ALL			0xFFFFFFFF

/*
 * hwspc_audit_blk_t - HW block that invoked hwspc_audit_wkblist().
 */
typedef enum hwspc_audit_blk {
	HWSPC_AUDIT_BLK_NONE = 0,	/* No hw_misc[] decode requested */
	HWSPC_AUDIT_BLK_1AB,		/* RPHGET */
	HWSPC_AUDIT_BLK_2A,		/* RxFifo:  ctrlhw.rxfifo (HWA1b/2a ingress) */
	HWSPC_AUDIT_BLK_2B,		/* RxCple:  ctrlhw.cple.rx (HWA2b egress) */
	HWSPC_AUDIT_BLK_3A,		/* TxPost:  ctrlhw.txpost (HWA3a ingress) */
	HWSPC_AUDIT_BLK_3B,		/* TxFifo:  ctrlhw.txfifo (HWA3b egress) */
	HWSPC_AUDIT_BLK_4B		/* TxCple:  ctrlhw.cple.tx (HWA4b egress) */
} hwspc_audit_blk_t;

/*
 * hwspc_audit_wkblist - Walk and validate every WKB in an HWSPC pktlist.
 *
 * Checks PVMAP compliance, Nbuff pointer types, fragment counts/lengths,
 * and db_pool assignments.  Prints a tabular audit report with PASS/FAIL
 * per check.
 *
 * All addresses (head_dev, tail_dev, wkb:link, wkb:next, wkb:frag_data[])
 * must be in device format:
 *   - MPM addresses: VA (inside the PVMAP virtual window)
 *   - BPM addresses: PA with pcie_dma_h32 set in hi32
 * head_dev, tail_dev, wkb:link, wkb:next carry WKBUFF_PTR in lo2 bits.
 *
 * This function is strictly read-only: it does NOT modify any wkb fields.
 *
 * Parameters:
 *   dev       - HWSPC device context
 *   head_dev  - pktlist head in device format (pv64_t with WKBUFF_PTR lo2)
 *   tail_dev  - pktlist tail in device format (pv64_t with WKBUFF_PTR lo2)
 *   pdu_cnt   - expected number of MPDUs (LDR count)
 *   sdu_cnt   - expected total SDU count (sum of frag_num)
 *   blk       - HW block invoking this audit; selects wkb:hw_misc[] decode
 *   prefix    - string prefix for all printed messages
 *   func      - calling function name for error reporting
 *
 * Return FALSE if audit fails, TRUE if audit succeeds.
 */
bool hwspc_audit_wkblist(hwspc_dev_t *dev,
	pv64_t *head_dev, pv64_t *tail_dev,
	uint32 pdu_cnt, uint32 sdu_cnt, hwspc_audit_blk_t blk,
	const char *prefix, const char *func);

/*
 * hwspc_audit_wkblist_dump - Dump all WKBs in a packed/folded HWSPC pktlist.
 *
 * Parameters:
 *   dev       - hwspc device
 *   head_dev  - pktlist head in device format (pv64_t with WKBUFF_PTR lo2)
 *   blk       - HW block invoking this dump; selects wkb:hw_misc[] decode
 *   func      - caller name for debug output
 */
void hwspc_audit_wkblist_dump(hwspc_dev_t *dev, pv64_t *head_dev, hwspc_audit_blk_t blk,
	const char *func);

void hwspc_audit_spc_message_dump(hwspc_dev_t *dev, hwspc_message_t *msg,
	hwspc_ring_t *ring, const char *func, const char *prefix,
	bool is_request);

void hwspc_audit_txcple_cwi_dump(hwspc_dev_t *dev, void *wi_base,
	uint16 rd_idx, uint16 wr_idx, uint16 ring_depth, const char *tag);
void hwspc_audit_rxcple_cwi_dump(hwspc_dev_t *dev, void *wi_base,
	uint16 rd_idx, uint16 wr_idx, uint16 ring_depth, const char *tag);
void hwspc_audit_txpost_wi_dump(hwspc_dev_t *dev, void *wi_base,
	uint16 start_idx, uint16 count, uint16 ring_depth, const char *tag);
void hwspc_audit_rxpost_wi_dump(hwspc_dev_t *dev, void *wi_base,
	uint16 start_idx, uint16 count, uint16 ring_depth, const char *tag);

#else /* !HWSPC_AUDIT */
#define hwspc_audit_wkblist(dev, head_dev, tail_dev, pdu, sdu, blk, pfx, fn) \
	do { } while (0)
#define hwspc_audit_wkblist_dump(dev, head_dev, blk, func) \
	do { } while (0)
#define hwspc_audit_spc_message_dump(dev, msg, ring, func, pfx, is_rqst) \
	do { } while (0)
#define hwspc_audit_txcple_cwi_dump(dev, base, rd, wr, dep, tag) \
	do { } while (0)
#define hwspc_audit_rxcple_cwi_dump(dev, base, rd, wr, dep, tag) \
	do { } while (0)
#define hwspc_audit_txpost_wi_dump(dev, base, si, cnt, dep, tag) \
	do { } while (0)
#define hwspc_audit_rxpost_wi_dump(dev, base, si, cnt, dep, tag) \
	do { } while (0)
#endif /* HWSPC_AUDIT */
#endif /* _HWSPC_AUDIT_H_ */
