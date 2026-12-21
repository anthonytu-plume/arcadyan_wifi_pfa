/*
 * txstatus related routines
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
 * $Id: wlc_txs.h 879349 2026-09-21 08:19:32Z $
 */

#ifndef __wlc_txstatus_h__
#define __wlc_txstatus_h__

#include <typedefs.h>
#include <wlc_types.h>
#include <d11.h>
#include <wlc_macdbg.h>
#if defined(BCMMLC)
#include <bcmpcie.h>
#endif
#include <wlc_ampdu.h>

/* Allow reentrancy one time, the max rtc is 2. */
#define TX_STATUS_RTC_MAX      2

/* Partial bandwidth transmission reason enum
 * Maps to ucode ePartialBwTxReason enum values
 */
typedef enum wlc_partial_bw_tx_reason {
	WLC_PBWTX_NONE		= 0,	/* no BW change */
	WLC_PBWTX_NPCA		= 1,	/* NPCA transmission */
	WLC_PBWTX_DYNBW		= 2,	/* Dynamic BW transmission */
	WLC_PBWTX_TRIM_WIFI	= 3	/* Trim wifi 20M mode */
} wlc_partial_bw_tx_reason_t;

/* Tx status ack type enum */
typedef enum wlc_txs_ack_type {
	WLC_TXSACK_NOSUPR_ALLACKED	= 0,
	WLC_TXSACK_NOSUPR_FIRSTMPDU_NOTACKED	= 1,
	WLC_TXSACK_SUPR_SINGLE		= 2,
	WLC_TXSACK_SUPR_MULTIPLE	= 3,
} wlc_txs_ack_type_t;

/* Run time Context of TxStatus in process
 * - SW copy of frequently used corerev dependent variables
 * - Pre-calculate frequently used values like fifo and save it for ready-to-use
 * - State Machine variable like mpdu_cnt
 */
struct wlc_txs_rtc {
	int8	was_acked;
	int8	is_intermediate;
	int8	pm_indicated;
	uint8	suppr_ind;

	uint8	fifo;			/* Tx FIFO index derived from frameid */
	int8	tid;
	uint8	rate_idx;
	uint8	rate_flags;

	bool auto_rate;
	bool no_rtsel_upd;
	bool txs_mu;
	bool txs_bfm;
	bool txunfl_conceal;	/* txunderflow concealment indicator */
	wlc_txs_ack_type_t  txs_ack_type;
	uint16	linkmem_info;

	uint16	frameid;
	uint16	sequence;

	uint16	ncons;			/* SW copy : ncons */
	uint16	mpdu_cnt;		/* Count of MPDU's of an AMPDU processed corresponding
					 * to this TxStatus
					 */
	uint16	tx_cnt;			/* Tx mpdu count of last transmission.
					* When tx underflow concealment is enabled,
					* tx_cnt is effectively aggregation cnt.
					*/
	uint16	ack_cnt;		/* Acked mpdu count of last transmission */
	uint16	actual_tx_cnt;		/* Actual tx mpdu counts */

	uint16	rts_tx_cnt;
	uint16	frag_tx_cnt;

	uint16	cts_rx_cnt;
	uint16	raw_bits;

	uint16	phyerr;
	uint16	ackphyrxsh;

	uint16	ratemem_idx;

	int32	lasttxtime;	/* TSF timer value when this TxStatus unit is processed */
	uint32	ampdu_len;
	uint32	airtime;
	enum d11_txs_mutype_e txs_mutype;
	d11txsts_t	*d11txsts;	/* TxStatus read from D11MAC */
	wlc_txh_info_t	*txh_info;	/* Tx Header info of TxStatus in process */
	void		*ampdu_txs;
	void	*free_pdu;		/* Deferred PKT free */
	bool	in_use;			/* TxStatus is in process (Track for reentrancy) */
	bool	parsed;			/* MAC TxStatus unit is read and filled RTC */
	uint8	mlo_linkid;		/* MLO link where tx took place, used for psp/apsd */
	uint8	partial_bw_tx_reason;	/* Partial BW transmission reason */
};

/* WLAN TxStatus module info */
struct wlc_txs {
	wlc_txs_info_t	*txs_info;
	wlc_txs_rtc_t	rtc[TX_STATUS_RTC_MAX]; /* Run context of TxStatus in process */
#if defined(WLSPP) && !defined(DONGLEBUILD)
	uint16	spp_budget;		/* MPDUs budget allocated by SPP for the pending Statuses */
#endif /* WLSPP && !DONGLEBUILD */
	uint8	txs_type;		/* tx_status_type_t: Legacy, MLO Ncons etc */
	bool	pgi_pending;		/* TxStatus Page-in pending */
	bool	ampdu_pending;		/* AMPDU TxStatus is partially processed */

	bool	free_pending;		/* Freeing of TxStatus (and Packets) is pending */
	bool	utxd_pending;		/* UTXD reclaim is pending */
	uint8	in_use_cnt;		/* TxStatus is in process cnt (Track for reentrancy) */

#ifdef BCM_BUZZZ_LAT
	/* Stores the first mpdu's BUZZZ info needed to calculate uCode TxDeltas post TxS Resume */
	struct first_mpdu {
		uint32 enqts;
	} first_mpdu;
#endif /* BCM_BUZZZ_LAT */

};

#if defined(WL_MLO)
/** Tx Status MLO Ncons Statistics, per linkid 0 ~ 3 */
#define TXS_MN_STATS(txsi, linkid) \
({ \
	ASSERT((linkid) < PCIE_IPC_MLO_UNIT_MAX); \
	(&(txsi)->txs_mn_stats[linkid]); \
})

typedef struct txs_mn_stats	/** Tx Status Ncons statistics */
{
	uint32 processed;
	uint32 ncons;

} txs_mn_stats_t;
#endif /* WL_MLO */

typedef enum tx_status_type {
	TX_STATUS_LEGACY	= 0,
	TX_STATUS_MLO_NCONS	= 1,
	TX_STATUS_MLO_RATESEL	= 2,
	TX_STATUS_MLO_TXULTRIG	= 3,

	TX_STATUS_TYPE_MAX
} tx_status_type_t;

struct wlc_txs_info {
	wlc_info_t	*wlc;
	wlc_txs_t       *txs[TX_STATUS_TYPE_MAX];
	uint            n_txs;
#if defined(WL_MLO)
	txs_mn_stats_t	txs_mn_stats[PCIE_IPC_MLO_UNIT_MAX];
#if defined(WL_MLO_TXS_MN_STALL)
	/* Per-fifo frameid of the first freed packet during MLO Tx fifo sync */
	uint16 *txs_mn_stall_fid;
#endif /* WL_MLO_TXS_MN_STALL */
#endif /* WL_MLO */

	void		*txs_mem_ptr;
	uint32		txs_mem_sz;
};

#define TXS_IS_LEGACY(txs)		((txs)->txs_type == TX_STATUS_LEGACY)
#ifdef WL_MLO
#define TXS_IS_MLO_NCONS(txs)		((txs)->txs_type == TX_STATUS_MLO_NCONS)
#define TXS_IS_MLO_RATESEL(txs)		((txs)->txs_type == TX_STATUS_MLO_RATESEL)
#define TXS_IS_MLO_TXULTRIG(txs)	((txs)->txs_type == TX_STATUS_MLO_TXULTRIG)
#else /* ! WL_MLO */
#define TXS_IS_MLO_NCONS(txs)		FALSE
#define TXS_IS_MLO_RATESEL(txs)		FALSE
#define TXS_IS_MLO_TXULTRIG(txs)	FALSE
#endif /* ! WL_MLO */

#define TX_STATUS_GET_TXS(_txs_info, _type)	\
({						\
	ASSERT((_type) < TX_STATUS_TYPE_MAX);	\
	((_txs_info)->txs[_type]);		\
})

#define TX_STATUS_PGI_PEND(txs)			(txs)->pgi_pending
#define TX_STATUS_AMPDU_PEND(txs)		(txs)->ampdu_pending
#define TX_STATUS_FREE_PEND(txs)		(txs)->free_pending
#define TX_STATUS_UTXD_PEND(txs)		(txs)->utxd_pending
#define TX_STATUS_PEND(txs)			\
	(TX_STATUS_PGI_PEND(txs) || TX_STATUS_AMPDU_PEND(txs) || TX_STATUS_UTXD_PEND(txs))
#define TX_STATUS_IN_USE_CNT(txs)		(txs)->in_use_cnt

/** Unexpected tx status for A-MPDU rate update */
#define TX_STATUS_UNEXP_AMPDU(rtc) \
	(((rtc)->suppr_ind != TX_STATUS_SUPR_NONE) && \
	 ((rtc)->suppr_ind != TX_STATUS_SUPR_EXPTIME))

/** Unexpected tx status for rate update */
#define TX_STATUS_UNEXP(rtc)	((rtc)->is_intermediate && TX_STATUS_UNEXP_AMPDU(rtc))

#define TX_STATUS_GET_RTC(txs) \
({ \
	if ((txs)->in_use_cnt >= TX_STATUS_RTC_MAX) { \
		OSL_SYS_HALT(); \
	} \
	(&(txs)->rtc[(txs)->in_use_cnt]); \
})
#define TX_STATUS_RTC_GET_D11_TXS(rtc)		(rtc)->d11txsts
#define TX_STATUS_RTC_GET_TXH_INFO(rtc)		(rtc)->txh_info
#define TX_STATUS_RTC_GET_AMPDU_TXS(rtc)	(rtc)->ampdu_txs
#define TX_STATUS_RTC_IN_USE(rtc)		(rtc)->in_use
#define TX_STATUS_RTC_PARSED(rtc)		(rtc)->parsed
#define TX_STATUS_RTC_SET_D11_TXS(rtc, d11txsts, size) \
	((void)memcpy_s((rtc)->d11txsts, sizeof(d11txsts_t), (d11txsts), (size)))

/* NOTE: Irrespective of corerev, packet callbacks in TxStatus path always use status_bits in
 * Legacy Format (corerev < 40). Refer wlc_txs_d11txsts_to_pktcb_flags() for details.
 */
#define	TX_STATUS_NO_ACK		0x0
#define	TX_STATUS_ACK_RCV		0x00000002	/**< ACK received */
#define TX_STATUS_SUPR_MASK		0x0000003C	/**< suppress status bits (5:2) */
#define TX_STATUS_SUPR_SHIFT		2
#define	TX_STATUS_PMINDCTD		0x00000080	/**< PM mode indicated to AP */
#define	TX_STATUS_FRM_RTX_MASK		0x0000F000
#define	TX_STATUS_FRM_RTX_SHIFT		12
#define	TX_STATUS_MLO_LINKID_MASK	0x000F0000
#define	TX_STATUS_MLO_LINKID_SHIFT	16

#define TX_STATUS_MLO_LINKID_GET(txs) \
	((txs) & TX_STATUS_MLO_LINKID_MASK) >> TX_STATUS_MLO_LINKID_SHIFT

// ACK_RCV | SUPPR_IND | INTERMEDIATE | PMINDCTD
#define TX_STATUS_MASK			0x000000FE
#define TX_STATUS_BE			(TX_STATUS_ACK_RCV | TX_STATUS_PMINDCTD)

/* Tx Status module attach and detach handlers */
int	wlc_txs_attach(wlc_info_t *wlc);
void	wlc_txs_detach(wlc_txs_info_t *txs_info);

void wlc_pkttag_scb_restore(void *ctxt, void* p);

bool wlc_dotxstatus(wlc_info_t *wlc, wlc_txs_t *txs, wlc_txs_rtc_t *rtc);
uint wlc_txs_d11txsts_to_pktcb_flags(wlc_info_t *wlc, wlc_txs_rtc_t *rtc);
bool wlc_should_retry_suppressed_pkt(wlc_info_t *wlc, void *p, uint status);
void wlc_print_txstatus(wlc_info_t *wlc, wlc_txs_t *txs, wlc_txs_rtc_t *rtc);

void wlc_dump_raw_txs(wlc_info_t *wlc, wlc_txs_t* txs, wlc_txs_rtc_t *rtc);
extern void wlc_txs_dump_status_info(wlc_info_t *wlc, wlc_txs_t *txs, wlc_txs_rtc_t *rtc,
	uint queue);

#ifdef WL_TXS_LOG
void wlc_txs_hist_pkg80(wlc_info_t *wlc, d11txsts_pkg80_t *pkg80);
void wlc_txs_mlo_hist_pkg64(wlc_info_t *wlc, d11txsts_mn_pkg64_t *pkg64);
#endif /* WL_TXS_LOG */

#ifdef WL_MLO
void wlc_txs_mn_stats_update(wlc_info_t *wlc, wlc_txs_rtc_t *rtc);
#ifdef WL_MLO_TXS_MN_STALL
void wlc_txs_mn_store_stall_frameid(wlc_info_t *wlc, uint16 fifo, void *pkt);
bool wlc_txs_mn_is_stall(wlc_info_t *wlc, uint16 fifo, uint16 frameid);
#endif /* WL_MLO_TXS_MN_STALL */
extern void wlc_txs_mlo_txs_deinit(wlc_info_t *wlc);
extern int wlc_txs_mlo_txs_init(wlc_info_t *wlc);
extern void wlc_txfail_account_common(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, struct scb *scb,
	wlc_txs_t *txs, d11txsts_t *d11txsts, wlc_txh_info_t *txh_info, uint32 nlost,
	uint8 ac, bool is_ampdu);
#endif /* WL_MLO */
#ifdef WL_TRAFFIC_THRESH
extern void
wlc_traffic_thresh_incr(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, wlc_txh_info_t *txh_info,
	uint queue);
#endif /* WL_TRAFFIC_THRESH */
#endif /* __wlc_txstatus_h__ */
