/*
 * 802.11ax MU scheduler and scheduler statistics module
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
 * $Id: wlc_musched.h 879539 2026-09-24 16:08:17Z $
 */

#ifndef _wlc_muscheduler_h_
#define _wlc_muscheduler_h_

#include <wlc_types.h>

/* musched dl policy definition */
#define MUSCHED_DL_POLICY_DISABLE		0
#define MUSCHED_DL_POLICY_FIXED			1
#define MUSCHED_DL_POLICY_TRIVIAL		2
#define MUSCHED_DL_POLICY_MAX			MUSCHED_DL_POLICY_TRIVIAL
#define MUSCHED_DL_POLICY_AUTO			-1

/* RU alloc mode */
#define MUSCHED_RUALLOC_AUTO		-1
#define MUSCHED_RUALLOC_CFGTBL		0 /* based on rucfg table */
#define MUSCHED_RUALLOC_VASIP		1 /* ucode decides ru sizes and vasip decides ru idx */
#define MUSCHED_RUALLOC_UCODE		2 /* ucode decides both ru sizes and ru idx */
#define MUSCHED_RUALLOC_DYN		3 /* ucode decides both ru sizes and ru idx */
#define MUSCHED_RUALLOC_WFA20IN80	4 /* vasip based- minRU alloc */
#define MUSCHED_RUALLOC_MAX		MUSCHED_RUALLOC_WFA20IN80

#ifdef WL11BE
#define MUSCHED_RU_TYPE_NUM		N_RU_MRU_TYPES
#else
#define MUSCHED_RU_TYPE_NUM		N_RU_TYPES
#endif

/* OMU-DSO per-subband histogram columns: 160MHz PPDU uses a compact 3-entry range,
 * 320MHz PPDU an 8-entry range indexed by OMU_SB_*. */
#define MUSCHED_DSO_SB160_NUM		3
#define MUSCHED_DSO_SB320_NUM		8
#define MUSCHED_DSO_SB_NUM		(MUSCHED_DSO_SB160_NUM + MUSCHED_DSO_SB320_NUM)

#ifdef WL11BE
#define MUSCHED_RU_IDX_NUM		EHT_MAX_3x996_484_RU_INDX /* 106 */
#define N_80MHZ_SEGMENTS		4 /** 4*80MHz = 320MHz = max EHT bandwidth */
#else
#define MUSCHED_RU_IDX_NUM		HE_MAX_2x996_TONE_RU_INDX /* 68 */
#define N_80MHZ_SEGMENTS		2 /** 2*80MHz = 160MHz = max VHT/HE bandwidth */
#endif /* WL11BE */

#define MUSCHED_RU_BMP_COL_SZ		((MUSCHED_RU_IDX_NUM - 1) / 8 + 1) /* HE:9, EHT: 14 */

#ifdef BCM_HMO_RU_CFG
/* Total 5KB size for RU config table
 * 5 (BW20..320) x 16 (user rows) x 16 (columns) x 2 (sizeof uint16) x 2 (data + ack)
 * First 2.5KB part is for data RU config and second 2.5KB part is for ack RU config
 */
#define RU_CFG_HME_BYTES (5 * 16 * 16 * 2 * 2)
#define RU_CFG_DATA_HME_BYTES (5 * 16 * 16 * 2)

extern int	wlc_muscheduler_link_hme(wlc_info_t *wlc);
#endif /* BCM_HMO_RU_CFG */

/* attach/detach */
wlc_muscheduler_info_t *wlc_muscheduler_attach(wlc_info_t *wlc);
void wlc_muscheduler_detach(wlc_muscheduler_info_t *musched);

/* DL OFDMA */
#define WLC_OFMDMA_MAX_RU	16 /* Max number of RUs per PPDU for an OFDMA frame
				    * This number will chip specific
				    */
#define MUSCHED_RU_IDX_7B_MASK		0x7f
#define MUSCHED_RU_IDX_7B(ru)		((ru) & MUSCHED_RU_IDX_7B_MASK)

extern const uint8 per_bw_max_minru[];
#ifdef WL11BE
extern const uint8 per_bw_max_minmru[];
#endif /* WL11BE */

extern int wlc_musched_set_dlpolicy(wlc_muscheduler_info_t *musched, int16 dl_policy);
extern int wlc_scbmusched_set_dlschpos(wlc_muscheduler_info_t *musched, scb_t* scb, int8 schpos);
extern int wlc_scbmusched_get_dlsch(wlc_muscheduler_info_t *musched, scb_t* scb,
	int8* schidx, int8* schpos);
extern void wlc_scbmusched_set_dlofdma(wlc_muscheduler_info_t *musched, scb_t* scb, bool enable);

extern uint8 wlc_musched_get_rualloctype(wlc_muscheduler_info_t *musched, bool is_eht);
extern void wlc_musched_config_ru_alloc_type(wlc_muscheduler_info_t *musched);
extern int wlc_musched_get_dlpolicy(wlc_muscheduler_info_t *musched);

#ifdef BCMDBG_DUMP_MSCHED
extern int wlc_musched_upd_ru_stats(wlc_muscheduler_info_t *musched, struct scb *scb,
	wlc_txs_t *txs, wlc_txs_rtc_t *rtc);
#ifdef BCMDBG_DUMP_MSCHED_EXT
extern int wlc_musched_upd_ru_rate_stats(wlc_muscheduler_info_t *musched, struct scb *scb,
	wlc_txs_t *txs, wlc_txs_rtc_t *rtc, uint rateidx, uint32 tx_cnt, uint32 txsucc_cnt);
extern int wlc_musched_upd_su_rate_stats(wlc_muscheduler_info_t *musched, struct scb *scb,
	uint rateidx, uint32 tx_cnt, uint32 txsucc_cnt);
#endif /* BCMDBG_DUMP_MSCHED_EXT */
#endif /* BCMDBG_DUMP_MSCHED */

#ifdef PKTQ_LOG
int wlc_musched_dp_stats(wlc_muscheduler_info_t *musched, wlc_txs_t *txs, wlc_txs_rtc_t *rtc,
	uint8 * count);
#endif

bool wlc_musched_scb_isdlofdma_eligible(wlc_muscheduler_info_t *musched, scb_t* scb);
extern void BCMWATCHDOG(wlc_musched_fill_link_entry)(wlc_muscheduler_info_t *musched,
	wlc_bsscfg_t *cfg, scb_t *scb, d11linkmem_entry_t *link_entry);
extern void wlc_musched_link_entry_dump(d11linkmem_entry_t *link_entry, bcmstrbuf_t *b);
extern void wlc_musched_admit_dlclients(wlc_muscheduler_info_t *musched);
extern void wlc_musched_get_min_dlofdma_users(wlc_muscheduler_info_t *musched,
	uint16 *min_users, bool *allow_bw160);
extern void wlc_musched_update_dlofdma(wlc_muscheduler_info_t *musched, scb_t* scb);
extern bool wlc_musched_wfa20in80_enab(wlc_muscheduler_info_t *musched);
extern bool wlc_musched_is_mix_eht_uhr_active(wlc_muscheduler_info_t *musched);
extern bool wlc_musched_is_mix_eht_uhr(wlc_muscheduler_info_t *musched);
extern void wlc_musched_switch_ack_policy(wlc_muscheduler_info_t *musched);
extern void wlc_musched_config_upd(wlc_muscheduler_info_t *musched);
#ifdef WL11BE
extern void wlc_musched_upd_ucode_rucfg(uint16 pp_bmp, enum wlc_bw_e target_bw, wlc_info_t *wlc);
/* NPCA-dedicated write into ucode MRU/RU config table */
extern void wlc_musched_upd_ucode_rucfg_npca(uint16 pp_bmp, enum wlc_bw_e target_bw,
	wlc_info_t *wlc);
void wlc_musched_print_mru_info(uint8 ru_idx_use_bmap[N_80MHZ_SEGMENTS][MUSCHED_RU_BMP_COL_SZ],
	bcmstrbuf_t *b);
#endif /* WL11BE */
#endif /* _wlc_muscheduler_h_ */
