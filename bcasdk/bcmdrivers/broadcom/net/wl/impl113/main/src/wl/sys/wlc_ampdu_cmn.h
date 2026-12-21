/*
 * A-MPDU (with extended Block Ack) related header file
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
 * $Id: wlc_ampdu_cmn.h 879349 2026-09-21 08:19:32Z $
*/

#ifndef _wlc_ampdu_ctl_h_
#define _wlc_ampdu_ctl_h_
extern int wlc_ampdu_init(wlc_info_t *wlc);
extern void wlc_ampdu_deinit(wlc_info_t *wlc);

extern void scb_ampdu_cleanup(wlc_info_t *wlc, struct scb *scb);
extern void scb_ampdu_cleanup_all(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg);
extern int wlc_frameaction_ampdu(wlc_info_t *wlc, struct scb *scb,
	struct dot11_management_header *hdr, uint8 *body, int body_len);

extern void wlc_scb_ampdu_enable(wlc_info_t *wlc, struct scb *scb);
extern void wlc_scb_ampdu_disable(wlc_info_t *wlc, struct scb *scb);

#define AMPDU_MAX_SCB_TID	NUMPRIO	/* max tid; 8 */
#define AMPDU_ALL_TID_BITMAP	NBITMASK(AMPDU_MAX_SCB_TID)
/** frame type enum for epoch change */
enum {
	AMPDU_NONE	= 0,
	AMPDU_11N	= 1,
	AMPDU_11VHT	= 2,
	AMPDU_11HE	= 3,
	AMPDU_11EHT	= 4,
	AMPDU_UNKNOWN	= AMPDU_NONE
};

#ifndef WL_EAP_STATS
/* move to wlioctl.h */
#define AMPDU_MAX_MCS		31	/**< we don't deal with mcs 32 */
#define AMPDU_MAX_VHT		48	/**< VHT MCS 0-9 + prop 10-11 times Nss 4 */
#define AMPDU_MAX_HE		48	/**< HE MCS 0-11 times Nss 4 */
#define	AMPDU_MAX_HE_GI		4	/**< HE guard intervals LTF-GI */
#define AMPDU_MAX_EHT		WLC_EHT_MCSNSS_STORE_ELMTS(4) /**< EHT MCS 0-13 times Nss 4 */
#define	AMPDU_MAX_EHT_GI	4	/**< EHT guard intervals LTF-GI */
#endif /* !WL_EAP_STATS */
#define AMPDU_MAX_ULMU_EHT	AMPDU_MAX_EHT
#define AMPDU_MAX_ULMU_HE	AMPDU_MAX_HE
#ifdef WL11BE
#define AMPDU_MAX_ULMU		AMPDU_MAX_ULMU_EHT
#else
#define AMPDU_MAX_ULMU		AMPDU_MAX_ULMU_HE
#endif
#ifdef WL11BN
#define AMPDU_MAX_UHR		WLC_UHR_MCSNSS_STORE_ELMTS(4) /**< MCS 0-13,17,19,20,23 x Nss 4 */
#define AMPDU_MAX_UEQM		5  /**< UHR ueqm pattern number 0-3 */
#endif /* WL11BN */

/* Technology type (tt) */
enum ampdu_ppdu_tt_e {
	AMPDU_PPDU_TT_SU	= 0,
	AMPDU_PPDU_TT_MMU	= 1, /**< MUMIMO */
	AMPDU_PPDU_TT_OMU	= 2, /**< MU OFDMA */
	AMPDU_PPDU_TT_MOM	= 3, /**< MUMIMO + OFDMA */
	AMPDU_PPDU_TT_MAX	= 4
};

#define IS_TT_MUMIMO(ampdu_tt) ((ampdu_tt == AMPDU_PPDU_TT_MMU) || \
				(ampdu_tt == AMPDU_PPDU_TT_MOM))

/**
 * Translates between enum d11_txs_mutype_e and enum ampdu_ppdu_tt_e
 *
 * @param[in] mutype  enum d11_txs_mutype_e
 * @return    enum ampdu_ppdu_tt_e
 */
#define AMPDU_PPDU_TT(txmu, mutype)  \
	((!txmu) ? AMPDU_PPDU_TT_SU : \
	(((mutype) == TX_STATUS_MUTP_VHTMU) ? AMPDU_PPDU_TT_MMU : \
	((mutype) & TX_STATUS_MUTP_HEMOM)))

#define AMPDU_VALIDATE_TID(ampdu, tid, str) \
	if (tid >= AMPDU_MAX_SCB_TID) { \
		WL_ERROR(("wl%d: %s: invalid tid %d\n", ampdu->wlc->pub->unit, str, tid)); \
		WLCNTINCR(ampdu->cnt->rxunexp); \
		return; \
	}

#ifndef WL_EAP_STATS
/* move to wlioctl.h */
/** Macro's to deal with noncontiguous range of MCS values */
#define AMPDU_N_11N_MCS		(AMPDU_MAX_MCS + 1)
#define MCS2IDX(mcs)	(mcs)
#define AMPDU_HT_MCS_ARRAY_SIZE (AMPDU_N_11N_MCS + 1) /* one extra for mcs-32 */
#endif /* !WL_EAP_STATS */

extern int wlc_send_addba_req(wlc_info_t *wlc, struct scb *scb, uint8 tid, uint16 wsize,
	uint8 ba_policy, uint8 delba_timeout, uint8 token);
extern void *wlc_get_bar_frame(wlc_info_t *wlc, struct scb *scb, uint8 tid,
	uint16 start_seq, uint16 cf_policy, bool *blocked);
extern int wlc_send_delba(wlc_info_t *wlc, struct scb *scb, uint8 tid, uint16 initiator,
	uint16 reason);

extern void wlc_ampdu_recv_ctl(wlc_info_t *wlc, struct scb *scb, uint8 *body,
	int body_len, uint16 fk);
extern void wlc_ampdu_recv_delba(wlc_info_t *wlc, struct scb *scb,
	uint8 *body, int body_len);
extern void wlc_ampdu_recv_addba_req(wlc_info_t *wlc, struct scb *scb,
	uint8 *body, int body_len);

#if defined(WLCNT) && defined(WL11K_ALL_MEAS)
extern void wlc_ampdu_get_stats(wlc_info_t *wlc, rrm_stat_group_12_t *g12);
extern uint32 wlc_ampdu_getstat_rxampdu(wlc_info_t *wlc);
extern uint32 wlc_ampdu_getstat_rxmpdu(wlc_info_t *wlc);
extern uint32 wlc_ampdu_getstat_rxampdubyte_h(wlc_info_t *wlc);
extern uint32 wlc_ampdu_getstat_rxampdubyte_l(wlc_info_t *wlc);
extern uint32 wlc_ampdu_getstat_ampducrcfail(wlc_info_t *wlc);
#endif /* WLCNT || WL11K_ALL_MEAS */

extern void * wlc_buzzz_mac_stainfo(wlc_info_t *wlc, void *bcm_buzzz_cur, void *bcm_buzzz_end);
#endif /* _wlc_ampdu_ctl_h_ */
