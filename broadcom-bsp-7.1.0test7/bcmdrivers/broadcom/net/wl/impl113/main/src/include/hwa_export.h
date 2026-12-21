/*
 * HWA library exported routines.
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
 * $Id: hwa_export.h 880313 2026-10-09 10:28:24Z $
 */

#ifndef _HWA_EXPORT_H
#define _HWA_EXPORT_H

/**
 * -----------------------------------------------------------------------------
 * HWA Core 0x851
 *
 * Family   Revision     Chips
 * ------   --------     ----------------------------
 * HWA2.0   128          43684Ax (Deprecated/Deleted)
 * HWA2.1   129          43684Bx
 * HWA2.1   130          43684Cx
 * HWA2.2   131           6715A0 (Deprecated/Deleted)
 * HWA2.2   132           6715A1 (Deprecated/Deleted)
 * HWA2.2   133           6715B0
 * HWA2.3   134           6717A0
 * HWA2.4   135           6726B0
 * HWA2.5   136           6718A0
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * -----------------------------------------------------------------------------
 */

// List all revisions first. -DBCMHWA = ### specified in #chip#.mk file.
#define HWA_REVISION_ID         (BCMHWA)

#define HWA_FAMILY(corerev) (HWAREV_GE((corerev), 135) ? "2.4" : \
	HWAREV_GE((corerev), 134) ? "2.3" : \
	HWAREV_GE((corerev), 131) ? "2.2" : "2.1")

#define HWA_DEFAULT	0x00000100	/* Supported  HWA revs: 136(6718a0) */

/* For undefined values, use defaults */
#ifndef HWACONF
#define HWACONF	HWA_DEFAULT
#endif

#define _HWACONF_HAS(config, val)	(((config) & (1U << (val))) != 0)
#define _HWACONF_IS(config, val)	((config) == (1U << (val)))
#define _HWACONF_GE(config, val)	(((config) & (0 - (1U << (val)))) != 0)
#define _HWACONF_GT(config, val)	(((config) & (0 - 2 * (1U << (val)))) != 0)
#define _HWACONF_LT(config, val)	(((config) & ((1U << (val)) - 1)) != 0)
#define _HWACONF_LE(config, val)	(((config) & (2 * (1U << (val)) - 1)) != 0)

#define HWACONF_BASE		128
#define HWACONF_WIDTH		32
#define HWACONF_CHK(val, base)	(((val) >= (base)) && ((val) < ((base) + HWACONF_WIDTH)))
#define HWACONF_REV(val, base)	(HWACONF_CHK(val, base) ? ((val) - (base)) : (0))

#define HWACONF_HAS(val) (\
	(HWACONF_CHK(val, HWACONF_BASE) && _HWACONF_HAS(HWACONF, HWACONF_REV(val, HWACONF_BASE))))
#define HWACONF_IS(val) (\
	(HWACONF_CHK(val, HWACONF_BASE) && _HWACONF_IS(HWACONF, HWACONF_REV(val, HWACONF_BASE))))
#define HWACONF_GE(val) (\
	(HWACONF_CHK(val, HWACONF_BASE) && _HWACONF_GE(HWACONF, HWACONF_REV(val, HWACONF_BASE))))
#define HWACONF_GT(val) (\
	(HWACONF_CHK(val, HWACONF_BASE) && _HWACONF_GT(HWACONF, HWACONF_REV(val, HWACONF_BASE))))
#define HWACONF_LT(val) (\
	(HWACONF_CHK(val, HWACONF_BASE) && _HWACONF_LT(HWACONF, HWACONF_REV(val, HWACONF_BASE))))
#define HWACONF_LE(val) (\
	(HWACONF_CHK(val, HWACONF_BASE) && _HWACONF_LE(HWACONF, HWACONF_REV(val, HWACONF_BASE))))

#define HWAREV_IS(var, val)	(HWACONF_HAS(val) && (HWACONF_IS(val) || ((var) == (val))))
#define HWAREV_GE(var, val)	(HWACONF_GE(val) && (!HWACONF_LT(val) || ((var) >= (val))))
#define HWAREV_GT(var, val)	(HWACONF_GT(val) && (!HWACONF_LE(val) || ((var) > (val))))
#define HWAREV_LT(var, val)	(HWACONF_LT(val) && (!HWACONF_GE(val) || ((var) < (val))))
#define HWAREV_LE(var, val)	(HWACONF_LE(val) && (!HWACONF_GT(val) || ((var) <= (val))))

#define HWACOMBO(corerev)	(HWAREV_IS(corerev, 137) || HWAREV_IS(corerev, 141))

#include <hwa_defs.h>

// Forward declarations
struct hwa_dev;

// Global HWA device pointer
extern struct hwa_dev *hwa_dev;

// Aggregation Compact WI format. 0 means no aggregation
#define HWA_PCIEIPC_WI_AGGR_CNT     0 // 1a, 2b, 4b aggregation

// Processing HWA DPC functions with bound or not.
#define HWA_PROCESS_BOUND           TRUE
#define HWA_PROCESS_NOBOUND         FALSE

// Access to hwa_dev pointer in WL
#define WL_HWA_DEVP(wlc)	hwa_dev

// HWA capabilities
void    hwa_caps(struct hwa_dev *dev, struct bcmstrbuf *b);
// HWA BM pool use
void    hwa_print_pooluse(struct hwa_dev *dev);

// Fixed length of Rx buffers posted
uint16  hwa_rxpost_data_buf_len(void);

// When HWA1a and HWA1b are built, SW can allocate an RPH from HWA1a
int     hwa_rph_allocate(uint32 *bufid, uint16 *len, dma64addr_t *haddr64,
            bool pre_req);

// Exported to WL BMAC which allocates the DMA rings and passes address to HWA1b
void    BCMUCODEFN(hwa_rxfill_fifo_attach)(void *wlc, uint32 core, uint32 fifo,
            uint32 depth, dma64addr_t fifo_addr, uint32 dmarcv_ptr, bool hme_macifs);
// Free a simple or paired RxBuffer into S2H RxFree interface
int     hwa_rxfill_rxbuffer_free(struct hwa_dev *dev, uint32 core,
            hwa_rxbuffer_t *rx_buffer, bool has_rph);
void    hwa_rxfill_link_pcie_ipc(struct hwa_dev *dev);

// Handle MAC DMA reset
int     hwa_rxpath_dma_reset(struct hwa_dev *dev);
#ifdef HWA_MLO_BUILD
int     hwa_rxpath_mlo_dma_reset(struct hwa_dev * dev);
#endif
// Reclaim MAC Rx DMA posted buffer
void    hwa_rxpath_dma_reclaim(struct hwa_dev *dev);

#define HWA_TXPOST_SCHED_COUNT_MAX      255 // size of uint8

#define HWA_TXPOST_HISTOGRAM_MAX        64
#define HWA_TXPOST_HISTOGRAM_UNIT_SHIFT 1

// Issue a TxPost schedule command request to HWA3a
int     hwa_txpost_schedcmd_request(struct hwa_dev *dev,
            uint32 flowring_id, uint16 rd_idx, uint32 transfer_count, uint8 sched_flags);
// HWA3a FRC Management
int     hwa_txpost_frc_table_config(struct hwa_dev *dev, uint32 ring_id,
            uint8 ifid, uint16 ring_size, dma64addr_t *haddr64, uint8 ether_ip_enab);
void    hwa_txpost_frc_table_config_pack_n_wi(struct hwa_dev *dev, uint32 ring_id,
	uint8 tid, uint16 scb_flowid);
int     hwa_txpost_frc_table_reset(struct hwa_dev *dev, uint32 ring_id);
// Handle SW allocate tx buffer from TxBM.
void    *hwa_txpost_txbuffer_get(struct hwa_dev *dev, bool use_resv_pool,
	bool update_hbm_credit);
// Schedule command histogram
uint32  *hwa_txpost_histogram(struct hwa_dev *dev, bool clear);
// Forward packets to WL layer
void    hwa_txpost_wl_sendup(void *info, uint32 type, void* head, void* tail,
	uint32 pkt_count, uint32 wi_count, uint8 sqs_client);
// Dump TxPost HWA packet
void    hwa_txpost_dump_pkt(void *pkt, struct bcmstrbuf *b,
	const char *title, uint32 pkt_index, bool one_shot);
void    _hwa_txpost_dump_pkt(void *pkt, struct bcmstrbuf *b,
	const char *title, uint32 pkt_index, bool one_shot, bool raw);

#define HWA_TXFIFO_LIMIT_THRESHOLD      63
#define HWA_TXFIFO_EMPTY_THRESHOLD      33

// Configure a TxFIFO's pkt and aqm descriptor ring context in HWA AXI memory
int     hwa_txfifo_config(struct hwa_dev *dev, uint32 core, uint32 fifo_idx,
            dma64addr_t fifo_base, uint32 fifo_depth,
            dma64addr_t aqm_fifo_base, uint32 aqm_fifo_depth, bool hme_macifs);
// Prepare to disable 3b block before MAC suspend.
void    hwa_txfifo_disable_prep(struct hwa_dev *dev, uint32 core);
// Enable or Disable 3b block
void    hwa_txfifo_enable(struct hwa_dev *dev, uint32 core, bool enable);
// Reclaim MAC Tx DMA posted packets
void    hwa_txfifo_dma_reclaim(struct hwa_dev *dev, uint32 core, bool is_mlo);
// Reset TxFIFO's curr_ptr and last_ptr of pkt and aqm ring context in HWA AXI memory
void    hwa_txfifo_dma_init(struct hwa_dev *dev, uint32 core, uint32 fifo_idx);
// Get TxFIFO's active descriptor count
uint    hwa_txfifo_dma_active(struct hwa_dev *dev, uint32 core, uint32 fifo_idx);
// Clear OvflowQ pkt_count, mpdu_count to avoid 3b process reclaimed packets
void    hwa_txfifo_clear_ovfq(struct hwa_dev *dev, uint32 core, uint32 fifo_idx);
// Handle a request from WLAN driver for transmission of a packet chain
bool    hwa_txfifo_pktchain_xmit_request(struct hwa_dev *dev, uint32 core,
            uint32 fifo_idx, void *pktchain_head, void *pktchain_tail,
            uint16 pkt_count, uint16 mpdu_count, uint16 txdescs);
// Is the TXFIFO Pktchain Ring full.
bool    hwa_txfifo_pktchain_ring_isfull(struct hwa_dev *dev);
// SW Shadow list mpdu count
uint16	hwa_txfifo_shadow_count(struct hwa_dev *dev, int fifo_idx);
// Provide the TXed packet
void    *hwa_txfifo_getnexttxp32(struct hwa_dev *dev, uint32 fifo_idx, uint32 range);
// Like hwa_txfifo_getnexttxp32 but no reclaim
void    *hwa_txfifo_peeknexttxp(struct hwa_dev *dev, uint32 fifo_idx);
// Put the TXed packet back to head of shadow
void     hwa_txfifo_put2txphead(struct hwa_dev *dev, uint32 fifo_idx, void *pkt);
// HWA txfifo map function.
int     hwa_txfifo_map_pkts(struct hwa_dev *dev, uint32 fifo_idx, void *cb, void *ctx);
// HWA txfifo dump packet function.
void    hwa_txfifo_dump_pkt(void *pkt, struct bcmstrbuf *b, const char *title, bool one_shot);

#if defined(BCMDBG) || defined(HWA_DUMP)
void    hwa_txfifo_dump_shadow(struct hwa_dev *dev, struct bcmstrbuf *b, uint32 fifo_idx);
void    hwa_txfifo_dump_ovfq(struct hwa_dev *dev, struct bcmstrbuf *b, uint32 fifo_idx);
void	hwa_txfifo_dump_fifoctx(struct hwa_dev *dev, struct bcmstrbuf *b, uint8* bin_buf,
		uint32 fifo_idx);
void	hwa_store_fifoctx(struct hwa_dev *dev, uint8 *p_hwa_fifoctx_buf, uint16 hwa_fifoctx_size);
#endif /* BCMDBG */
#if defined(VELOCE_TXS_STALL_WAR)
bool    hwa_txfifo_is_aqm_empty(struct hwa_dev *dev, uint32 fifo_idx, uint32 loop_empty_cnt);
#endif

void    hwa_txfifo_ld_upd_wait_to_finish(struct hwa_dev *dev);

/* Macros to access HWA HW header */
#define HWA_PGI_RX_RECV_HISTOGRAM_MAX        64
#define HWA_PGI_RX_RECV_HISTOGRAM_UNIT_SHIFT 2

// Intended to not have HWAPKTSETNEXT
//#define HWAPKTSETNEXT(p, n)             (LBP(p)->control.next = LBP(n))
#define HWAPKTSETLINK(p, n)             (LBP(p)->control.link = LBP(n))
#define HWAPKTFLOWID(p)                 (LBFP(p)->fraginfo.tx.flowring_id)
#define HWAPKTTXPOSTETHTYPE(p) \
	(*(uint16 *)&(PPLBUF(p)->data_buffer[HWA_TXPOST_ETHTYPE_OFFSET_BYTES]))
#define HWAPKTPRIO(p)                   (LBP(p)->control.prio)
#define HWAPKTTXPOSTDATA(p) \
	(&(PPLBUF(p)->data_buffer[HWA_TXPOST_DATA_OFFSET_BYTES]))
#define HWAPKTLEN(p)                    (LBP(p)->control.len)
#define HWAPKTHDATA(p, ix)              (LBFP(p)->fraginfo.data_buf_haddr64[ix])
#define HWAPKTHLEN(p, ix)               (LBFP(p)->fraginfo.host_datalen[ix])
#define HWAPKTNDESC(p)                  (LBP(p)->control.txfifo.num_desc)
#define HWAPKTAMSDUTLEN(p)              (LBP(p)->control.txfifo.amsdu_total_len)
#define HWAPKTMACLLCINSFLAGS(p)         (LBP(p)->control.txfifo.LLCSNAP_ins_flags)
#define HWAPKTTXDMAFLAGS(p)             (LBP(p)->control.txfifo.txdma_flags)
#define HWAPKTSETDATA(p, data)          do {} while (0) // use PKTSETBUF if need
#define HWAPKTSETLEN(p, len)            do {} while (0) // use PKTSETLEN if need
#define HWAPKTSETHLEN(p, ix, len)       (LBFP(p)->fraginfo.host_datalen[ix] = (len))
#define HWAPKTSETNDESC(p, num)          (LBP(p)->control.txfifo.num_desc = (num))
#define HWAPKTSETAMSDUTLEN(p, len)      (LBP(p)->control.txfifo.amsdu_total_len = (len))
#define HWAPKTSETMACLLCINSFLAGS(p, val) (LBP(p)->control.txfifo.LLCSNAP_ins_flags = (val))
#define HWAPKTSETTXDMAFLAGS(p, flags)   (LBP(p)->control.txfifo.txdma_flags = (flags))

// Check if there is space to add workitem for the D2H RxCompletion common ring
bool    hwa_rxcple_resource_avail_check(struct hwa_dev *dev);
// Commit all added WI to the D2H RxCompletion common ring
void    hwa_rxcple_commit(struct hwa_dev *dev);
// Current added WIs for the D2H RxCompletion common ring
uint16  hwa_rxcple_pend_item_cnt(struct hwa_dev *dev);
// Add a RxCompletion WI to the circular WI array
int     hwa_rxcple_wi_add(struct hwa_dev *dev, void * rxcpl_info_s);
#if defined(HNDRCH)
// Add a RxCompletion RCH to the circular WI array
int	hwa_rxcple_rch_add(struct hwa_dev *dev, void * rxcpl_info_s);
#endif /* HNDRCH */

// Check if there is space to add workitem for the D2H TxCompletion common ring
bool    hwa_txcple_resource_avail_check(struct hwa_dev *dev);

// Commit all added WI to the D2H TxCompletion common ring
void    hwa_txcple_commit(struct hwa_dev *dev);

// Current added WIs for the D2H TxCompletion common ring
uint16  hwa_txcple_pend_item_cnt(struct hwa_dev *dev);

// Add a TxCompletion WI to the curcular WI array
int     hwa_txcple_wi_add(struct hwa_dev *dev, uint32 pktid, uint16 ringid, uint8 ifindx,
	bool pcap, bool bq_drain, uint16 pktdata_lsb16);

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Common Function
 * +--------------------------------------------------------------------------+
 */
// Maxinum amsdu_aggsf supported on Packet-Pager.
uint8   hwa_pktpgr_max_aggsf(struct hwa_dev *dev);

void	hwa_txs_pktflag_reset(struct hwa_dev *dev, void* pkt);

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP DBM Management Function
 * +--------------------------------------------------------------------------+
 */
#ifdef HWA_PKTPGR_DBM_AUDIT_ENABLED
void    _hwa_pktpgr_dbm_audit(struct hwa_dev *dev, void *ddbm, bool dir_tx, uint32 type,
            const bool alloc, const char *func, uint32 line);
void    _hwa_dbm_idx_audit(struct hwa_dev *dev, uint32 dbm_idx, bool dir_tx, uint32 type,
            const bool alloc, const char *func, uint32 line);

#define hwa_pktpgr_dbm_audit(dev, ddbm, dir_tx, type, alloc) \
	_hwa_pktpgr_dbm_audit(dev, ddbm, dir_tx, type, alloc, __FUNCTION__, __LINE__)
#define hwa_dbm_idx_audit(dev, dbm_idx, dir_tx, type, alloc) \
	_hwa_dbm_idx_audit(dev, dbm_idx, dir_tx, type, alloc, __FUNCTION__, __LINE__)
#else
#define hwa_pktpgr_dbm_audit(dev, ddbm, dir_tx, type, alloc) do {} while (0)
#define hwa_dbm_idx_audit(dev, dbm_idx, dir_tx, type, alloc) do {} while (0)
#endif

uint16  hwa_pktpgr_hdbm_availcnt(struct hwa_dev *dev);
uint16  hwa_pktpgr_ddbm_max(struct hwa_dev *dev);
uint16  hwa_pktpgr_hdbm_max(struct hwa_dev *dev);
uint16  hwa_pktpgr_lbufpool_hdbm_max_usage(struct hwa_dev *dev);

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Transfer DDBM Data Buffer To Host Memory Routines
 * +--------------------------------------------------------------------------+
 */
void    hwa_pktpgr_txlfrag_ext_buf_fixup(struct hwa_dev *dev, void * txlbuf);
void    *hwa_pktpgr_mgmt_pkt_to_ddbm(struct hwa_dev *dev, void *mgmt_pkt);

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Page In Service Function
 * +--------------------------------------------------------------------------+
 */
// Wait for all pagein TxS be processed
void    hwa_pktpgr_txstatus_wait_to_finish(struct hwa_dev *dev, int fifo_idx);

// Increment mpdu_inflight at SPP enqueue time (called from wlc_spp_txs_req)
void    hwa_txstat_spp_enq(struct hwa_dev *dev, uint16 fifo_idx, uint16 mpdu_count);
// Decrement mpdu_inflight for a TXS request canceled from the SPP queue
void    hwa_txstat_spp_cancel(struct hwa_dev *dev, uint16 fifo_idx, uint16 mpdu_count);

// Process pending TxS to drain more DDBM
void    hwa_pktpgr_txstatus_drain_ddbm(struct hwa_dev *dev);

// Wait for all pagein TxPost be processed
void    hwa_pktpgr_txpost_wait_to_finish(struct hwa_dev *dev);

/* Function in hwa_mac.c */
// PageIn Rx recv histogram
uint32  *hwa_rxfill_pagein_rx_recv_histogram(struct hwa_dev *dev, bool clear);

// Check TX/AQM status.
bool    hwa_txfifo_descs_isfull(struct hwa_dev *dev, uint fifo, uint16 txdescs, uint16 aqmdescs);

// Check aqm avail space
uint16	hwa_txfifo_aqm_avail(struct hwa_dev *dev, uint fifo);

// Check txd avail space
uint16	hwa_txfifo_txd_avail(struct hwa_dev *dev, uint fifo);

// HW Shadow list mpdu count
uint16	hwa_txfifo_shadow_hw_count(struct hwa_dev *dev, int fifo_idx);

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Page Out Service Function
 * +--------------------------------------------------------------------------+
 */
void    hwa_pktpgr_pageout_wait_to_finish(struct hwa_dev *dev);

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Page Manager Service Function
 * +--------------------------------------------------------------------------+
 */
void    hwa_pktpgr_pagemgr_alloc_rx_wait_to_finish(struct hwa_dev *dev);
void    hwa_pktpgr_pagemgr_alloc_tx_wait_to_finish(struct hwa_dev *dev);
void    hwa_pktpgr_pagemgr_tag_pull_wait_to_finish(struct hwa_dev *dev);

#ifdef HWA_PKTPGR_PQP
void    hwa_pktpgr_pagemgr_pqc_reset(struct hwa_dev *dev, uint16 pqc_id);
void    hwa_pktpgr_pagemgr_pqc_push_wait_to_finish(struct hwa_dev *dev);
void    hwa_pktpgr_pagemgr_pqc_join_wait_to_finish(struct hwa_dev *dev);
void    hwa_pktpgr_pagemgr_pqc_pull_wait_to_finish(struct hwa_dev *dev);
void    hwa_pktpgr_pagemgr_puq2pqc_wait_to_finish(struct hwa_dev *dev);
#endif /* HWA_PKTPGR_PQP */

// Free Simple-RxLfrag. No RSP
void    hwa_pktpgr_free_rx(struct hwa_dev *dev, hwa_pp_lbuf_t *pktlist_head,
            hwa_pp_lbuf_t * pktlist_tail, int pkt_count);

// Free RxPostHostInfo. No RSP
void    hwa_pktpgr_free_rph(struct hwa_dev *dev, uint32 host_pktid,
            uint16 host_datalen, dma64addr_t data_buf_haddr64);

// Free TxLfrag. No RSP
void    hwa_pktpgr_free_tx(struct hwa_dev *dev, hwa_pp_lbuf_t *pktlist_head,
            hwa_pp_lbuf_t * pktlist_tail, int pkt_count);
void    hwa_pktpgr_free_tx_and_update_hbm_credit(struct hwa_dev *dev,
	hwa_pp_lbuf_t *pktlist_head, hwa_pp_lbuf_t * pktlist_tail, int pkt_count);

void    hwa_pktpgr_free_ddbm_only(struct hwa_dev *dev, void* ddbm);

// Check DDBM resource before pagemgr pull
bool    hwa_pktpgr_pagemgr_pull_ddbm_avail_check(struct hwa_dev *dev, uint16 hbm_mpdu_count);

// Reclaim SW rxlbufpool / txlbufpool / pqplbufpool (PageMgr)
void    hwa_pktpgr_lbufpools_reclaim(struct hwa_dev *dev);

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP Host Packet Queue Pull/Push Function
 * +--------------------------------------------------------------------------+
 */
// Forward declarations
struct spktq;

#ifdef HWA_PKTPGR_PSPL_USE_PQP
// Move PQC content of specific fifo to temparary sync PQC content
void    hwa_pktpgr_pqc_move_from_hpktq_to_hsyncq(struct hwa_dev *dev, int fifo_idx);
#endif

// Push pkts to HDBM due to low DDBM resource
void    hwa_pktpgr_txfifo_shadow_push_to_host(struct hwa_dev *dev, int fifo_idx,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc);

// Pull pkts from HDBM for later page out process
bool    hwa_pktpgr_txfifo_shadow_pull_from_host(struct hwa_dev *dev, int fifo_idx,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc, bool push_to_host);

// Pull pkts from HDBM syncq for later page out process
bool    hwa_pktpgr_txfifo_shadow_pull_from_hsyncq(struct hwa_dev *dev,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc, bool push_to_host);

// Free pulled pkts to release DDBM resource
void    hwa_pktpgr_txfifo_shadow_free_pulled_pkts(struct hwa_dev *dev, int fifo_idx,
	struct spktq *pkt_list,	hwa_pp_pqc_t *pqc);

// Move Tx Shadow context to Packet Queue Context(PQC) directly.
void    hwa_pktpgr_txfifo_shadow_to_pqc(struct hwa_dev *dev, int fifo_idx, hwa_pp_pqc_t *pqc);

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP PQP Service Function
 * +--------------------------------------------------------------------------+
 */
#if defined(HNDPQP)
void    hwa_pktpgr_pqp_pgi_spl_set(struct hwa_dev *dev, bool pqp_pgi_spl);
#ifndef HWA_PKTPGR_PQP
// SW PacketQueuePager page-in allocation of DBM packets managed by PacketPager
// in private pqplbufpool. Allocated DBM packet has a HBM paired packet
void    hwa_pktpgr_pqplbufpool_fill(struct hwa_dev *dev);
int     hwa_pqp_pkt_cnt(struct hwa_dev *dev); // pkts available in pqplbufpool
void  * hwa_pqp_pkt_get(struct hwa_dev *dev); // allocate a pkt from pqplbufpool
#else /* HWA_PKTPGR_PQP */
void    hwa_pktpgr_pqp_pgo(struct hwa_dev *dev, uint16 pqc_id, uint16 pqc_mode,
	uint16 mpdu_count, void *pktlist_head, void *pktlist_tail);
void    hwa_pktpgr_pqp_join(struct hwa_dev *dev, uint16 pqc_mode,
	uint16 pqc_A, uint16 pqc_B);
int     hwa_pktpgr_pqp_pgi(struct hwa_dev *dev, uint16 pqc_id, uint16 mpdu_count);
#endif /* HWA_PKTPGR_PQP */
#endif /* HNDPQP */

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP DMA Reclaim/Map Callback Function
 * +--------------------------------------------------------------------------+
 */
// Pagein packets in HW shadow to SW shadow.
bool    hwa_pktpgr_txfifo_shadow_reclaim(struct hwa_dev *dev, uint32 fifo_idx, bool fifo_sync);

// Reset the pgi_itxs bitmap when txfifo will be reset.
void    hwa_pktpgr_txfifo_reset_pgi_itxs_bmp(struct hwa_dev *dev, uint32 fifo_idx);

// Remove specific packets in PageOut Req Q to SW shadow.
void    hwa_pktpgr_pageout_ring_shadow_reclaim(struct hwa_dev *dev, uint32 fifo_idx);

// Check pageout request ring is stopped
bool    hwa_pktpgr_pageout_ring_stopped(struct hwa_dev *dev);

// Prepare map pkts
void    hwa_pktpgr_map_pkts_prep(struct hwa_dev *dev);

// Done of map pkts process
void    hwa_pktpgr_map_pkts_done(struct hwa_dev *dev);

// Map pkts in pager rings
void    hwa_pktpgr_ring_map_pkts(struct hwa_dev *dev, void *cb, void *ctx);

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP D2H Txstatus HPKTQ Push/Pull  Function
 * +--------------------------------------------------------------------------+
 */
#ifdef HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL
void    hwa_pktpgr_pciedev_d2h_txs_push_to_host(struct hwa_dev *dev,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc);
bool    hwa_pktpgr_pciedev_d2h_txs_pull_from_host(struct hwa_dev *dev,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc);
void    hwa_pktpgr_pciedev_d2h_txs_pktflag_reset(struct hwa_dev *dev, void* pkt);

/* Function in hwa_pcie.c */
// Check if there is space to add workitem for the D2H txs packet
bool    hwa_txcple_d2h_txs_pull_resources_avail_check(struct hwa_dev *dev);
void    hwa_txcple_pciedev_d2h_txs_push_to_host(struct hwa_dev *dev);
// Flush d2h_txs_q to HDBM before reinit (avoids 10 s drain timeout)
void    hwa_txcple_d2h_txs_pre_reinit(struct hwa_dev *dev);
// After reinit: migrate stale d2h_txs HDBM chain to fresh DDBMs and rebuild pqc
void    hwa_txcple_d2h_txs_pqc_recover(struct hwa_dev *dev);
#endif /* HWA_PKTPGR_PCIEDEV_D2H_TXS_USE_PSPL */

#if defined(PCIE_D2H_DOORBELL_RINGER)
void    hwa_rxcpl_pciedev_doorbell(struct hwa_dev *dev);
#endif

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP RXCPL RCH HPKTQ Push/Pull  Function
 * +--------------------------------------------------------------------------+
 */
#ifdef HWA_PKTPGR_RXCPLE_CWI_USE_PSPL
void    hwa_pktpgr_rxcple_wi_push_to_host(struct hwa_dev *dev,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc);
bool    hwa_pktpgr_rxcple_wi_pull_from_host(struct hwa_dev *dev,
	struct spktq *pkt_list, hwa_pp_pqc_t *pqc);
void    hwa_pktpgr_rxcple_wi_free_pulled_pkts(struct hwa_dev *dev,
	struct spktq *pkt_list,	hwa_pp_pqc_t *pqc);

/* Function in hwa_pcie.c */
void    hwa_rxcple_wi_add_from_host(struct hwa_dev *dev);
// Flush pending CWI DBMs to HDBM before reinit (one-shot, avoids 10 s drain timeout)
void    hwa_rxcple_cwi_pre_reinit(struct hwa_dev *dev);
// After reinit: migrate stale HDBM CWI chain to fresh DDBMs and rebuild pqc
void    hwa_rxcple_cwi_pqc_recover(struct hwa_dev *dev);
#endif /* HWA_PKTPGR_RXCPLE_CWI_USE_PSPL */

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP TxCpl Function in hwa_pcie.c
 * +--------------------------------------------------------------------------+
 */
// Check if there are spaces to add workitem for the D2H TxCompletion common ring
bool    hwa_txcple_resources_avail_check(struct hwa_dev *dev, void *p);

/**
 * +--------------------------------------------------------------------------+
 *  HWAPP HBM Available Credit Section
 * +--------------------------------------------------------------------------+
 */
#define hwa_hbm_avail(dev) \
({ \
	ASSERT((dev)->hbm_avail_sw >= 0); \
	(dev)->hbm_avail_sw; \
})

#define hwa_hbm_avail_add(dev, delta) \
({ \
	(dev)->hbm_avail_sw += (delta); \
})

#define hwa_hbm_avail_sub(dev, delta) \
({ \
	(dev)->hbm_avail_sw -= (delta); \
	ASSERT((dev)->hbm_avail_sw >= 0); \
	if ((dev)->hbm_avail_sw < (dev)->hbm_avail_low_wtrmrk)	{	\
		(dev)->hbm_avail_low_wtrmrk = (dev)->hbm_avail_sw;	\
	}	\
})

#define hwa_hbm_low_wtrmrk(dev) \
({ \
	(dev)->hbm_avail_low_wtrmrk; \
})

#define hwa_hbm_low_wtrmrk_reset(dev) \
({ \
	(dev)->hbm_avail_low_wtrmrk = (dev)->hbm_avail_sw; \
})

#define hwa_hbm_credit_skip(dev) \
({ \
	(dev)->hbm_credit_skip; \
})

#define hwa_hbm_credit_skip_set(dev, set) \
({ \
	(dev)->hbm_credit_skip = (set); \
})

// +--------------------------------------------------------------------------+
//  MLO routines
// +--------------------------------------------------------------------------+
#ifdef HWA_MLO_BUILD
void    BCMATTACHMLOFN(hwa_mlo_preconfig)(struct hwa_dev *dev);
void    BCMATTACHMLOFN(hwa_mlo_config)(struct hwa_dev *dev);
void  * hwa_mlo_rx_dma_regs(struct hwa_dev *dev, uint32 fifo);
void    hwa_mlo_rcvlazy_update(struct hwa_dev *dev, uint32 intrcvlazy);
bool    hwa_mlo_is_enable(struct hwa_dev *dev);
void    hwa_rxfill_pagein_mlo_rx_dump(struct hwa_dev *dev, bool clear, struct bcmstrbuf *b);
uint16  hwa_mlo_rxmode_copycount(struct hwa_dev *dev);
uint16  hwa_mlo_rxfill_pairrx_mpduext_offset(struct hwa_dev *dev);
#endif /* HWA_MLO_BUILD */
#ifdef PAIRRXLFRAG_DYN
void    hwa_rxfill_preinit_prx_off(struct hwa_dev *dev);
#endif

/*
 * -----------------------------------------------------------------------------
 * Section: MAC Configuration
 * -----------------------------------------------------------------------------
 */
// HWA Dev and Common register configuration
typedef enum hwa_mac_config
{
	HWA_HC_HIN_REGS       = 0, // HWA dev: Setup the hc_hin register pointer
	HWA_MAC_AXI_BASE      = 1, // Direct access to MAC HWA 2a register file
	                           // HWA Common register configuration
	HWA_MAC_BASE_ADDR     = 2, // MAC Base address
	HWA_MAC_FRMTXSTATUS   = 3, // MAC FrmTxStatus
	HWA_MAC_DMA_PTR       = 4, // MAC DMA Pointer
	HWA_MAC_IND_XMTPTR    = 5, // MAC IND XMT Pointer
	HWA_MAC_IND_QSEL      = 6, // MAC IND QSel
	HWA_HC_HIN_MLO_REGS   = 7, // HWA dev: Setup the hc_hin_mlo register pointer
	HWA_MAC_CONFIG_MAX    = 8
} hwa_mac_config_t;

// Invoked by MAC to configure the HWA Common block registers
void    hwa_mac_config(struct hwa_dev *dev, hwa_mac_config_t config, uint32 core,
            volatile void *ptr, uint32 val);

/*
 * -----------------------------------------------------------------------------
 * Section: Software Doorbell - Wake host network processor thread on core
 * -----------------------------------------------------------------------------
 */
typedef enum hwa_sw_doorbell
{
	HWA_TX_DOORBELL        = 0, // TxPost RD Index update
	HWA_RX_DOORBELL        = 1, // RxPost RD Index update
	HWA_TXCPL_DOORBELL     = 2, // TxCPL WR Index update
	HWA_RXCPL_DOORBELL     = 3  // RxCPL WR Index update
} hwa_sw_doorbell_t;

// Register a software doorbell - write configure value to a Runner register
void    hwa_sw_doorbell_request(struct hwa_dev *dev, hwa_sw_doorbell_t request,
	uint32 index, dma64addr_t haddr64, uint32 value);

// HWA 3a packet chain will be splited into two types of PTKC by SW
typedef enum hwa_pktc_type
{
	HWA_PKTC_TYPE_UNICAST        = 0,
	HWA_PKTC_TYPE_UNICAST_LEGACY = 1,
	HWA_PKTC_TYPE_BCMC           = 2,
	HWA_PKTC_TYPE_FLOW_MISMATCH  = 3,
	HWA_PKTC_TYPE_MAX            = 4
} hwa_pktc_type_t;

#if defined(BCMDBG) || defined(HWA_DUMP)
/* HWA blocks identified by a 32 bit block_bitmap, used in debug dump */
#define HWA_DUMP_TOP            (1 <<  0)
#define HWA_DUMP_CMN            (1 <<  1)
#define HWA_DUMP_DMA            (1 <<  2)
#define HWA_DUMP_1A             (1 <<  3)
#define HWA_DUMP_1B             (1 <<  4)
#define HWA_DUMP_2A             (1 <<  5)
#define HWA_DUMP_2B             (1 <<  6)
#define HWA_DUMP_3A             (1 <<  7)
#define HWA_DUMP_3B             (1 <<  8)
#define HWA_DUMP_4B             (1 << 10)
#define HWA_DUMP_PP             (1 << 11)
#define HWA_DUMP_ALL            (0xFFFFFFFF)

// Max 5 cores
#define HWA_RX_CORE_ALL         (0x1F)

int     hwa_wl_dump(void *ctx, struct bcmstrbuf *b);
int     hwa_dhd_dump(struct hwa_dev *dev, char *dump_args);
void    hwa_dump(struct hwa_dev *dev, struct bcmstrbuf *b, uint32 block_bitmap,
	bool verbose, bool dump_regs, bool dump_txfifo_shadow, uint8 *fifo_bitmap,
	uint32 rx_cores);
#else
// Dump HWA blocks for release build
void    hwa_dump_ext(struct hwa_dev *dev, struct bcmstrbuf *b);
#endif

#if defined(WLTEST) || defined(HWA_DUMP) || defined(BCMDBG_ERR)
int     hwa_dbg_regread(struct hwa_dev *dev, char *type, uint32 reg_offset, int32 *ret_int_ptr);
#if defined(WLTEST)
int     hwa_dbg_regwrite(struct hwa_dev *dev, char *type, uint32 reg_offset, uint32 val);
#endif
#endif

void    hwa_macdbg_dump(struct hwa_dev *dev);
void    hwa_macdbg_fatal_error(struct hwa_dev *dev);

int     hwa_wl_dump_ext(void *ctx, struct bcmstrbuf *b);
// OSL related API
void    hwa_osl_detach(struct hwa_dev *dev);

extern void hwa_schedule_rxfill(struct hwa_dev *dev);

// Others
struct hwa_dev *BCMATTACHFN(hwa_attach)(void *wlc, uint device, osl_t *osh,
            volatile void *regs, si_t *sih, uint unit, enum bustype_e bustype);
void    BCMATTACHFN(hwa_detach)(struct hwa_dev *dev);
void	BCMATTACHFN(hwa_bind_hme)(void);
void    hwa_config(struct hwa_dev *dev);
void    hwa_set_reinit(struct hwa_dev *dev);

#ifdef HWA_FATAL_REINIT_BUILD
// Query whether a fatal reinit is pending
bool    hwa_is_fatal_reinit(struct hwa_dev *dev);
#endif /* HWA_FATAL_REINIT_BUILD */

// HWA HME MACIFS offload
#define HWA_HME_MACIFS_NONE        (0)
#define HWA_HME_MACIFS_RX          (1 << 0)
#define HWA_HME_MACIFS_TX          (1 << 1)
#define HWA_HME_MACIFS_RX_TX       (HWA_HME_MACIFS_RX | HWA_HME_MACIFS_TX)
#define HWA_HME_MACIFS_RX_EN(dev)  (hwa_hme_macifs_modes(dev) & HWA_HME_MACIFS_RX)
#define HWA_HME_MACIFS_TX_EN(dev)  (hwa_hme_macifs_modes(dev) & HWA_HME_MACIFS_TX)
#define HWA_HME_MACIFS_EN(dev)     (hwa_hme_macifs_modes(dev) & HWA_HME_MACIFS_RX_TX)
uint8   hwa_hme_macifs_modes(struct hwa_dev *dev);

// HWA DMA IDX UNIT MODE
#define HWA_DMA_BYTE_BASE_IDX_UPD  (0)
#define HWA_DMA_DESC_BASE_IDX_UPD  (1)
void    hwa_dma_idx_unit_mode_init(struct hwa_dev *dev);

#ifdef HWA_MLO_BUILD
void hwa_mlo_start(struct hwa_dev *dev);
void hwa_mlo_stop(struct hwa_dev *dev);
void hwa_mlo_role_reconfig(struct hwa_dev *dev, uint8 new_mlo_unit);
#endif /* HWA_MLO_BUILD */

#endif	/* _HWA_EXPORT_H */
