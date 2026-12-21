/*
 * MU-MIMO transmit module for Broadcom 802.11 Networking Adapter Device Drivers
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
 * $Id: wlc_mutx.h 878191 2026-08-28 19:10:36Z $
 */

#ifndef _wlc_mutx_h_
#define _wlc_mutx_h_

#include <typedefs.h>
#include <wlc_types.h>
#include <wlc_mumimo.h>
#include <wlc_rate_sel.h>

#ifdef WL11BE
#define WL11BE_MU_BRINGUP	/* TODO:WL11BE:MU code under this #define to be revisited */
#endif /* WL11BE */

/* Standard attach and detach functions */
wlc_mutx_info_t* BCMATTACHFN(wlc_mutx_attach)(wlc_info_t *wlc);
void BCMATTACHFN(wlc_mutx_detach)(wlc_mutx_info_t *mu_info);

/* Call this API when a configuration or state change may affect whether MU TX can be active */
void wlc_mutx_active_update(wlc_mutx_info_t *mu_info);
extern uint32 wlc_mutx_get_admission_eviction_time_elapsed
			(wlc_mutx_info_t *mu_info, uint32 cur_time);
extern void wlc_mutx_set_admission_eviction_time_elapsed(wlc_mutx_info_t *mu_info, uint32 cur_time);
extern void wlc_mutx_admission_eviction_main(wlc_mutx_info_t *mu_info);
extern void wlc_mutx_mmu_fifo_alloc_scheduler(wlc_mutx_info_t *mu_info);
extern void wlc_mutx_dlofdma_admission_scheduler(wlc_mutx_info_t *mu_info);
void wlc_mutx_update_dl_mumimo_counters(wlc_mutx_info_t *mu_info, struct scb *scb, bool txs_mu,
	wlc_txs_t *txs, wlc_txs_rtc_t *rtc, ratespec_t rspec, uint16 tx_cnt, uint16 txsucc_cnt);

void wlc_mutx_update(wlc_info_t *wlc);
bool wlc_mutx_sta_on_hold(wlc_mutx_info_t *mu_info, struct scb *scb);
bool wlc_mutx_vht_sta_mumimo_link_permit(wlc_mutx_info_t *mu_info, struct scb *scb);
void BCMFASTPATH wlc_mutx_dl_mumimo_upd_interm_counters(wlc_mutx_info_t *mu_info, struct scb *scb,
	wlc_txs_t *txs, wlc_txs_rtc_t *rtc);

#define MUTX_SCHED_TIME_THRESHOLD 1000000 /* 1 second interval */
/* mutx state bitfield */
#define MUTX_OFF	0
#define MUTX_ON		1
#define MU_CLIENT_IDX_INV 0xff
#define MU_CLIENT_IDX_INV_EHT   0
#define MUTX_MAXGNUM	4	/* The max # of users in one group */

/* user_rotate_mult max/min */
#define USER_ROTATE_MULT_MAX	5
#define USER_ROTATE_MULT_MIN	0

typedef struct {
	uint8	state;
} mutx_state_upd_data_t;

extern int wlc_mutx_sta_mucidx_get(wlc_mutx_info_t *mu_info, struct scb *scb);
extern uint8 wlc_mutx_get_muclient_nrx(wlc_mutx_info_t *mu_info);
extern void wlc_mutx_update_hemmu_dsmps(wlc_mutx_info_t *mu_info, scb_t *scb);
extern void wlc_mutx_update_scb_oper_mode(wlc_mutx_info_t *mu_info, scb_t *scb, uint8 oper_mode);
extern void wlc_mutx_on_client_mu_disable(wlc_mutx_info_t *mu_info, scb_t *scb);
extern void wlc_mutx_twtsta_evict_from_dl_mumimo(wlc_mutx_info_t *mu_info, scb_t *scb);
extern void wlc_mutx_evict_dlofdma_client(wlc_mutx_info_t *mu_info, scb_t *scb);
extern void wlc_mutx_upd_min_dlofdma_users(wlc_mutx_info_t *mu_info);
extern void wlc_mutx_evict_all_muclients(wlc_mutx_info_t *mu_info);
extern void wlc_mutx_sounding_period_upd(wlc_mutx_info_t *mu_info, uint16 period);
extern void wlc_mutx_bss_admission_change(wlc_mutx_info_t *mu_info, wlc_bsscfg_t *cfg);
extern void wlc_mutx_config_umac_reorder(wlc_mutx_info_t *mu_info, bool onoff);
extern int wlc_mutx_config_rotate_mult(wlc_mutx_info_t *mu_info, int32 val);
extern void wlc_mutx_config_txtrig_burst_lmt(wlc_mutx_info_t *mu_info, bool disable);

#if defined(BCMDBG)
extern uint16 wlc_mutx_mu_clients_get_linkidxlist(wlc_mutx_info_t *mu_info, uint16* linkidxlist);
#endif

#if defined(WL_MU_TX)
extern bool wlc_mutx_is_ge_he_dl_mumimo_enab(wlc_mutx_info_t *mu_info);
extern bool wlc_mutx_is_pfmon_enab(wlc_mutx_info_t *mu_info);
#else /* WL_MU_TX */
#define wlc_mutx_is_ge_he_dl_mumimo_enab(mm)	FALSE
#define wlc_mutx_is_pfmon_enab(mm)	TRUE

#endif /* WL_MU_TX */

#endif   /* _wlc_mutx_h_ */
