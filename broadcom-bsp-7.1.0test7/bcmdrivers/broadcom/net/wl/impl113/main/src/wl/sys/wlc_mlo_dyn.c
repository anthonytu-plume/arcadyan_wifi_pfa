/*
 * 802.11be MLO Dynamic link selection algorithm.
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
 * $Id: wlc_mlo_dyn.c 879565 2026-09-24 21:54:48Z $
 */

/*
 * 802.11be MLO Dynamic Link Selection (DLS) algorithm for EMLSR clients.
 *
 * This module implements dynamic link selection and admission control for
 * Enhanced Multi-Link Single Radio (EMLSR) clients in Multi-Link Operation.
 * It provides callers with dynamic admission/eviction of EMLSR clients based
 * on effective bandwidth availability, shadow maxn (maximum user count)
 * management for MU scheduling, and link bandwidth optimization.
 *
 * Key functionality provided:
 * - EMLSR client admission/eviction based on link bandwidth availability
 * - Effective bandwidth (ebw) calculation and synchronization across links
 * - Shadow maxn updates for DL and UL MU scheduling (OFDMA/MU-MIMO)
 * - UL MU user counting and shadow maxn management for uplink scheduling
 * - Polling mechanism between MAP and AAPs to gather bandwidth information
 * - Link bandwidth tracking, asymmetric bandwidth detection, and link
 *   selection optimization
 * - TX duration and HOF (Head of Frame) delay tracking for performance
 *   metrics
 *
 * The algorithm runs periodically (watchdog) and on-demand (txstatus events)
 * to dynamically adjust EMLSR client admission and shadow maxn values,
 * ensuring optimal link utilization and MU scheduling capacity across the
 * MLD.
 */

#ifndef WL_MLO
#error "WL_MLO must be defined for wlc_mlo.c"
#endif /* !WL_MLO */
#ifndef BCMMLC
#error "BCMMLC must be defined to compile wlc_mlo_mlc.c"
#endif /* !WL_MLO */
#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmstdlib_s.h>
#include <bcmdefs.h>
#include <bcmwifi_channels.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <wlioctl.h>
#include <802.11.h>
#include <802.11be.h>
#include <wl_dbg.h>
#include <wlc_types.h>
#include <wlc_pub.h>
#include <wlc.h>
#include <wlc_hw_priv.h>
#include <wlc_cubby.h>
#include <wlc_scb.h>
#include <wlc_scb_ratesel.h>
#include <wlc_ampdu.h>
#include <wlc_ampdu_rx.h>
#include <wlc_ampdu_cmn.h>
#include <wlc_assoc.h>
#include <wlc_eht.h>
#include <wlc_mlo.h>
#define WLC_MLO_PRIVATE_OK
#include <wlc_mlo_priv.h>
#include <wlc_mlo_mlc.h>
#include <mlc_lib.h>
#include <wlc_mbss.h>
#include <wlc_ap.h>
#include <wlc_event_utils.h>
#include <wlc_icc.h>
#include <wlc_ratelinkmem.h>
#include <wlc_bmac.h>
#include <wlc_rx.h>
#include <bcmhme.h>
#include <wlc_macdbg.h>
#if !defined(DONGLEBUILD)
#include <wl_mlo_ipc.h>
#endif /* !DONGLEBUILD */
#include <wlc_rrm.h>
#include <wlc_amsdu.h>
#include <wlc_rate_sel.h>
#include <wlc_txs.h>
#if defined(WLTAF)
#include <wlc_taf.h>
#endif /* WLTAF */
#if defined(SCB_TRAFFIC_MONITOR)
#include <wlc_perf_utils.h>
#endif /* SCB_TRAFFIC_MONITOR */
#include <wlc_mlo_dyn.h>
#ifdef WL_LSAD
#include <wlc_lsa.h>
#endif /* WL_LSAD */

#define UPDATE_MOVING_AVG(p, cur, alpha) {(*p) -= (*p) >> (alpha); (*p) += (cur) >> (alpha);}

static uint32 wlc_mlo_dynlink_upd_interval(uint8 num_usr);
static void wlc_mlo_dynlink_main_ul(wlc_info_t *wlc);
static void wlc_mlo_dynlink_count_ulmu_users(wlc_info_t *wlc,
	mlo_dynlink_param_type_t *p_type, uint8 emlsr_type);
static uint32 wlc_mlo_dynlink_ebw_update(wlc_info_t *wlc);
static scb_mlo_unique_info_t* wlc_get_smloi_emlsr_info(wlc_info_t *wlc, struct scb *scb);
static uint16 wlc_mlo_dynlink_eml_bitmap_to_type(uint8 eml_bitmap);
static bool wlc_mlo_dynlink_ebw_cond(wlc_info_t *wlc, mlo_sms_dynlink_smaxn_t *p_global,
	mlo_dynlink_param_type_t *p_type, uint8 mlinkid);
static void wlc_mlo_dynlink_write_shadmaxn(wlc_info_t *wlc, mlo_smaxn_type_t *smaxn,
	uint8 emlsr_type);
static void wlc_mlo_dynlink_msg_poll_req_map(wlc_info_t *wlc);
static void wlc_mlo_dynlink_upd_txtech_bmp(wlc_info_t *wlc, mlo_sms_dynlink_poll_req_t *poll_req,
	uint8 *txtech_bmp);
void wlc_mlo_dynlink_upd_poll_req_template(wlc_info_t *wlc);
static void wlc_mlo_dynlink_upd_smaxn(wlc_info_t *wlc, mlo_sms_dynlink_smaxn_t *p_global);
static void wlc_mlo_dynlink_two_link_ids(uint8 eml_bitmap, uint8 *linkid0, uint8 *linkid1);
static bool wlc_mlo_dynlink_add_emlsr(wlc_info_t *wlc, wlc_bsscfg_t *cfg,
	scb_t *scb, scb_mlo_unique_info_t *smloi);
static void wlc_mlo_dynlink_incr_fat_emlsr(wlc_info_t *wlc, mlo_dynlink_param_type_t *p_type,
	scb_mlo_unique_info_t *smloi);
static void wlc_mlo_dynlink_decr_fat_emlsr(wlc_info_t *wlc, mlo_dynlink_param_type_t *p_type,
	scb_mlo_unique_info_t *smloi);
static void wlc_mlo_dynlink_decay_hofdelay(wlc_info_t *wlc);
static bool wlc_mlo_dynlink_decay_txdur(wlc_info_t *wlc);
static bool wlc_mlo_dynlink_isband_related(wlc_info_t *wlc, uint8 emlsr_type);
static void wlc_mlo_dynlink_upd_smaxn_map(wlc_info_t *wlc);
static void wlc_mlo_dynlink_upd_smaxn_map_ul(wlc_info_t *wlc);
static void wlc_mlo_dynlink_update_stats(wlc_info_t *wlc, uint8 upd_type);
static void wlc_mlo_dynlink_upd_smaxn_ulmu(wlc_info_t *wlc, mlo_sms_dynlink_smaxn_t *p_global);

/* The algorithmic sequence is
 * - MAP first decides if the effective bandwidth (ebw) info is needed or not
 *   if needed, sends a POLL request message to other AAPs, and those AAPs
 *   reply back to the MAP with its ebw info. And then update the shadmaxn values.
 *   if not needed, just update the shadmaxn values.
 * - Before updating shadmaxn, MAP first synchronize the necessary information in
 *   dynlink_param.global.
 *   After the obataining the global info, each AP computes the shadmaxn, and write on shmx.
 * - wlc_mlo_dynlink_main() is the main module which is invoked in two ways:
 *   1) every one second by the watchdog module, and
 *   2) upon receiving the ncons txstatus.
 *   In either way, if there is a change in the number of fat emlsr users,
 *   call wlc_mlo_dynlink_main().
 *   There is a timer check to avoid to frequent calls in a short period of time.
 * Document: page 18 at https://docs.google.com/presentation/d/
 *  1-d244kym1jZ8p11vKLe5YqE9tB8ngeb0qQ0gdWK6pRQ/edit#slide=id.g270e024155f_3_95
 */

void
wlc_mlo_dynlink(wlc_info_t *wlc)
{
	if (!wlc->pub->up || !wlc->clk) {
		return;
	}

	if (WLC_IS_MLC_MAIN(wlc) && wlc->mloi->dynlink_param.enabled) {
		wlc_mlo_dynlink_update_stats(wlc, DLS_UPDSTAT_BOTH);
	} else {
		wlc_mlo_dynlink_update_stats(wlc, DLS_UPDSTAT_UL);
	}

	wlc_mlo_dynlink_decay_hofdelay(wlc);

	if (!WLC_IS_MLC_MAIN(wlc) || !wlc->mloi->dynlink_param.enabled) {
		return;
	}
	wlc_mlo_dynlink_main_ul(wlc);

	wlc_mlo_dynlink_decay_txdur(wlc);
	wlc_mlo_dynlink_main(wlc, TRUE);
} /* wlc_mlo_dynlink */

static uint32
wlc_mlo_dynlink_upd_interval(uint8 num_usr)
{
	if (num_usr < 4) {
		return (MAX(num_usr, 1) * 50000);	// num_usr * 50ms
	} else {
		return 500000;		// 500 ms
	}
} /* wlc_mlo_dynlink_upd_interval */

void
wlc_mlo_dynlink_main(wlc_info_t *wlc, bool watchdog)
{
	mlo_dynlink_param_local_t *p_local;
	mlo_sms_dynlink_smaxn_t *p_global;
	mlo_dynlink_param_type_t *p_type;
	mlo_sms_dynlink_poll_req_t *temp_data;
	uint8	emlsr_type, linkid;
	uint32	cur_time, cur_upd_intvl;

	p_local = &wlc->mloi->dynlink_param.local;
	// avoid too much frequent MLC message exchange and smaxn update

	cur_time = (uint32)OSL_SYSUPTIME_US();
	cur_upd_intvl = wlc_mlo_dynlink_upd_interval(p_local->tot_num_fat_emlsr);
	if (!watchdog && ((uint32)(cur_time - p_local->last_updated_ts) <
		MIN(cur_upd_intvl, p_local->last_upd_intvl))) {
		// MIN is used to repond quickly when the number of changes
		// from and to a lower one.
		return;
	}

	/* per emlsr type,
	 * check if the effective bw (ebw) is needed and from which AAPs, and
	 * check if the highest max_bw user has asymmetric bw or not
	 */
	p_global = &wlc->mloi->dynlink_param.global;
	p_local->poll_rx_pend_bmp = 0;

	for (emlsr_type = 0; emlsr_type < EMLSR_TYPE_NUM; emlsr_type++) {
		p_type = &p_global->per_type_param[emlsr_type];
		if (!p_type->enabled) {
			continue;
		}
		if ((p_type->num_fat_emlsr >= 1) &&
			(p_type->num_fat_emlsr <= 4)) {
			FOREACH_BIT_IN_BMP(p_type->eml_bitmap, linkid) {
				if (MLO_UNIT_IS_ACTIVE(wlc->mlc_dev, linkid)) {
					setbit(&p_local->poll_rx_pend_bmp, linkid);
				}
			}
			p_type->txtech_bmp = 0;
		}
	}

	if (p_local->poll_rx_pend_bmp) {
		// poll ebw from each corresponding link.
		if (p_local->upd_dirty) {
			// update p_local->poll_req_msg_template
			// the number of fat emlsr users changed
			wlc_mlo_dynlink_upd_poll_req_template(wlc);
			p_local->upd_dirty = FALSE;
		}

		FOREACH_BIT_IN_BMP(p_local->poll_rx_pend_bmp, linkid) {
			mlo_sms_dynlink_poll_req_t sms_msg;
			if (linkid == WLC_LINKID(wlc)) {
				wlc_mlo_dynlink_msg_poll_req_map(wlc);
				clrbit(&p_local->poll_rx_pend_bmp, linkid);
				continue;
			}

			temp_data = &p_local->poll_req_msg_template[linkid];
			(void)memcpy_s(&sms_msg, sizeof(sms_msg),
				temp_data, sizeof(*temp_data));

			MLO_DYNLINK_DBG(("[%s] send POLL 0x%x %d\n",
				__FUNCTION__, p_local->poll_rx_pend_bmp, linkid));
			wlc_mlc_cmd_send_to_wlc(wlc, linkid, MLC_DYNLINK_POLL_REQ,
				&sms_msg, sizeof(sms_msg), WLC_LINKID(wlc));
		}
		/* wlc_mlo_dynlink_upd_smaxn_map() will be called after receiving
		 * the responses from all the AAPs.
		 */
	} else {
		if (p_local->upd_dirty) {
			// no ebw is needed, directly go setting smaxn.
			wlc_mlo_dynlink_upd_smaxn_map(wlc);
			p_local->upd_dirty = FALSE;
		} else {
			return;
		}
	}
	p_local->last_updated_ts = cur_time;
	p_local->last_upd_intvl = cur_upd_intvl;
} /* wlc_mlo_dynlink_main */

// update the effective bandwidth of local link
static uint32
wlc_mlo_dynlink_ebw_update(wlc_info_t *wlc)
{
	uint32 ebw;
	mlo_dynlink_param_local_t *p_local;
#if defined(SCB_TRAFFIC_MONITOR) || defined(WLTAF)
	uint32 sum_airtime = 0, max_airtime = 0;
	uint8 tid;
	uint32 idx;
	wlc_bsscfg_t *bsscfg;
	struct scb *scb;
	struct scb_iter scbiter;
#endif /* SCB_TRAFFIC_MONITOR || WLTAF */

	p_local = &wlc->mloi->dynlink_param.local;

#if defined(SCB_TRAFFIC_MONITOR)
	{
		traffic_mon_flow_t flow_stats;

		FOREACH_BSS(wlc, idx, bsscfg) {
			FOREACH_BSS_SCB(wlc->scbstate, &scbiter, bsscfg, scb) {
				if (!wlc_get_smloi_emlsr_info(wlc, scb)) {
					// aggregate airtime for non-emlsr users, BE and BK only
					for (tid = 0; tid <= PRIO_8021D_BK; tid++) {
						bzero(&flow_stats, sizeof(flow_stats));
						flow_stats.kind = TRAFFIC_MON_FLOW_TX;
						flow_stats.inc_rsb_stats = TRUE;
						if (wlc_traffic_mon_flow(wlc, SCB_FLOWID(scb), tid,
								&flow_stats, NULL) != BCME_OK) {
							continue;
						}
						if (!flow_stats.active) {
							continue;
						}
						sum_airtime += (uint32)flow_stats.tx.mon.airtime;
						if ((uint32)flow_stats.tx.mon.airtime >
						    max_airtime) {
							max_airtime =
								(uint32)flow_stats.tx.mon.airtime;
						}
					}
				}
			}
		}
	}
#elif defined(WLTAF)
	{
		wlc_taf_info_t *taf_info = wlc->taf_handle;
		taf_traffic_stats_t stats;
#ifdef WLTAB
		if (!TAF_TAB_ENABLED(wlc->pub)) {
			goto tab_airtime_end;
		}
		FOREACH_BSS(wlc, idx, bsscfg) {
			FOREACH_BSS_SCB(wlc->scbstate, &scbiter, bsscfg, scb) {
				if (!wlc_get_smloi_emlsr_info(wlc, scb)) {
					// aggregate the airtime usage of all non-emlsr users
					// only for BE and BK
					for (tid = 0; tid <= PRIO_8021D_BK; tid++) {
						bzero(&stats, sizeof(stats));
						stats.kind = TAF_TRAFFIC_STATS_TB;
						if (wlc_taf_traffic_stats(taf_info,
								SCB_FLOWID(scb), tid, &stats)
								!= BCME_OK) {
							continue;
						}
						if (!stats.active) {
							continue;
						}
						sum_airtime += stats.tb.status.airtime_consumed;
						if (stats.tb.status.airtime_consumed >
						    max_airtime) {
							max_airtime =
								stats.tb.status.airtime_consumed;
						}
					}
				}
			}
		}
		goto taf_airtime_end;
tab_airtime_end:
#endif /* WLTAB */
		/* to be deleted after tab is enabled permanently */
		FOREACH_BSS(wlc, idx, bsscfg) {
			FOREACH_BSS_SCB(wlc->scbstate, &scbiter, bsscfg, scb) {
				if (!wlc_get_smloi_emlsr_info(wlc, scb)) {
					// call only for BE and BK, for now.
					// To be optimized later.
					for (tid = 0; tid <= PRIO_8021D_BK; tid++) {
						bzero(&stats, sizeof(stats));
						stats.kind = TAF_TRAFFIC_STATS_TX;
						stats.inc_rsb_stats = TRUE;
						if (BCME_OK !=
							wlc_taf_traffic_stats(taf_info,
								SCB_FLOWID(scb), tid, &stats)) {
							continue;
						}
						if (!stats.active) {
							continue;
						}
						sum_airtime += (uint32)stats.tx.mon.airtime;
						if ((uint32)stats.tx.mon.airtime >
						    max_airtime) {
							max_airtime =
								(uint32)stats.tx.mon.airtime;
						}
					}
				}
			}
		}
#ifdef WLTAB
taf_airtime_end:
#endif /* WLTAB */
	}
#endif /* WLTAF */

#if defined(SCB_TRAFFIC_MONITOR) || defined(WLTAF)
	sum_airtime = MIN(sum_airtime, 1000);
	ebw = ((1000 - sum_airtime) * 5000) / (5000 + p_local->hofdelay_ma);
	if (ebw < max_airtime) {
		ebw = (ebw + max_airtime) / 2;
	}
	MLO_DYNLINK_DBG(("[%s] hofdelay_ma %d, sum_airtime %u.%u, ebw %u\n",
		__FUNCTION__, p_local->hofdelay_ma, sum_airtime / 10, sum_airtime % 10, ebw));
#else
	/* No traffic stats: ebw from hofdelay only (sum_airtime effectively 0) */
	ebw = (1000U * 5000) / (5000 + p_local->hofdelay_ma);

	MLO_DYNLINK_DBG(("[%s] hofdelay_ma %d, ebw %u\n", __FUNCTION__, p_local->hofdelay_ma, ebw));

#endif /* SCB_TRAFFIC_MONITOR || WLTAF */

	return ebw;
} /* wlc_mlo_dynlink_ebw_update */

/* find smloi pointer for the corresponding scb,
 * return NULL if doesn't exist.
 */
static scb_mlo_unique_info_t*
wlc_get_smloi_emlsr_info(wlc_info_t *wlc, struct scb *scb)
{
	scb_mlo_unique_info_t *smloi;

	if (!scb || !SCB_MLO_CAP(scb)) {
		return NULL;
	}
	smloi = SCB_MLO_CUBBY(wlc->mloi, scb);
	if (!smloi) {
		return NULL;
	}
	if (smloi->mlo_info.client_mode != MLO_EMLSR) {
		return NULL;
	}
	return smloi;
} /* wlc_get_smloi_emlsr_info */

void
wlc_mlo_dynlink_scb_admit_update(wlc_info_t *wlc, wlc_bsscfg_t *cfg,
	scb_t *scb,  scb_mlo_unique_info_t *smloi)
{
	uint8 eml_bitmap, linkid0, linkid1, link_bw0, link_bw1;
	uint8 emlsr_type = EMLSR_TYPE_INVALID;
	bool dyn_admitted;
	wlc_scb_mlo_info_t *mlo_info = &smloi->mlo_info;

	eml_bitmap = mlo_info->eml_bitmap;
	if (WLC_IS_MLC_MAIN(wlc)) {
		dyn_admitted = smloi->dyn_admitted;
		smloi->dyn_admitted = FALSE;

		if (bcm_cntsetbits(eml_bitmap) == 2) {
			if ((mlo_info->active_link_map & eml_bitmap) == eml_bitmap) {
				emlsr_type = wlc_mlo_dynlink_eml_bitmap_to_type(eml_bitmap);
			}
			if (dyn_admitted && (emlsr_type != smloi->emlsr_type)) {
				wlc_mlo_dynlink_del_emlsr(wlc, smloi, FALSE);
				dyn_admitted = FALSE;
			}
			wlc_mlo_dynlink_two_link_ids(eml_bitmap, &linkid0, &linkid1);
			if (!IS_LINK_ACTIVE_IN_CONNECTION(linkid0, smloi)) {
				link_bw0 = 0;
			} else {
				link_bw0 = smloi->rate_amsdu_info[linkid0].link_bw;
			}

			if (!IS_LINK_ACTIVE_IN_CONNECTION(linkid1, smloi)) {
				link_bw1 = 0;
			} else {
				link_bw1 = smloi->rate_amsdu_info[linkid1].link_bw;
			}

			if ((link_bw0 > 0) && (link_bw1 > 0)) {
				if (dyn_admitted) {
					link_bw0 -= BW_20MHZ;
					link_bw1 -= BW_20MHZ;
					if ((link_bw0 != smloi->dyn_linkbw[0]) ||
						(link_bw1 != smloi->dyn_linkbw[1])) {
						wlc_mlo_dynlink_del_emlsr(wlc, smloi, FALSE);
						dyn_admitted = FALSE;
					}
				}
				smloi->dyn_admitted = TRUE;
			}
			smloi->emlsr_type = emlsr_type;
		} else if (dyn_admitted) {
			wlc_mlo_dynlink_del_emlsr(wlc, smloi, FALSE);
			dyn_admitted = FALSE;
		}

		if (!dyn_admitted && smloi->dyn_admitted) {
			wlc_mlo_dynlink_add_emlsr(wlc, cfg, scb, smloi);
		} else if (dyn_admitted && !smloi->dyn_admitted) {
			wlc_mlo_dynlink_del_emlsr(wlc, smloi, TRUE);
		}
	} else {
		if (bcm_cntsetbits(eml_bitmap) == 2) {
			smloi->emlsr_type =
				wlc_mlo_dynlink_eml_bitmap_to_type(eml_bitmap);
		} else {
			smloi->emlsr_type = EMLSR_TYPE_INVALID;
		}
	}

} /* wlc_mlo_dynlink_scb_admit_update */

static uint16
wlc_mlo_dynlink_eml_bitmap_to_type(uint8 eml_bitmap)
{
	/* eml_bitmap		:  emlsr_type
	 * 3 (011 in binary)	:	2
	 * 5 (101 in binary)	:	1
	 * 6 (110 in binary)	:	0
	 * link id is assumed to be set only from 0,1,2.
	 * If otherwise, a different way of enumerating the radios is needed.
	 */
	switch (eml_bitmap) {
	case 3:
		return EMLSR_TYPE2;
	case 5:
		return EMLSR_TYPE1;
	case 6:
		return EMLSR_TYPE0;
	default:
		return EMLSR_TYPE_INVALID;
	}
} /* wlc_mlo_dynlink_eml_bitmap_to_type */

/*
 * Check if the given EMLSR type is band-related (involves the current link).
 *
 * Each EMLSR type represents a combination of 2 links involved in that particular EMLSR type.
 * The EMLSR type number itself indicates which link ID is NOT participating in that EMLSR type.
 * For example:
 *   - EMLSR_TYPE0: links 1 and 2 participate, link 0 does not
 *   - EMLSR_TYPE1: links 0 and 2 participate, link 1 does not
 *   - EMLSR_TYPE2: links 0 and 1 participate, link 2 does not
 *
 * This function determines whether a link/band is relevant for processing for the current
 * emlsr type.
 * in it, i.e., the EMLSR type number is different from the current link ID.
 *
 * Parameters:
 * wlc         - Pointer to wireless context structure
 * emlsr_type  - EMLSR type to check : EMLSR_TYPE0, EMLSR_TYPE1, EMLSR_TYPE2, or EMLSR_TYPE_INVALID
 *                 The type number equals the link ID that is NOT participating
 *
 * Returns:
 *   true if link is participating in the current EMLSR type, otherwise false
 */
static bool
wlc_mlo_dynlink_isband_related(wlc_info_t *wlc, uint8 emlsr_type)
{
	if ((emlsr_type == EMLSR_TYPE_INVALID) || (emlsr_type == WLC_LINKID(wlc))) {
		return FALSE;
	} else {
		return TRUE;
	}
} /* wlc_mlo_dynlink_isband_related */

static void
wlc_mlo_dynlink_two_link_ids(uint8 eml_bitmap, uint8 *linkid0, uint8 *linkid1)
{
	*linkid0 = __builtin_ctz(eml_bitmap);
	clrbit(&eml_bitmap, *linkid0);
	*linkid1 = __builtin_ctz(eml_bitmap);
} /* wlc_mlo_dynlink_two_link_ids */

// return TRUE if hb_scb_bw is asymmetric and ebw condition is met, and FALSE o/w.
static bool
wlc_mlo_dynlink_ebw_cond(wlc_info_t *wlc, mlo_sms_dynlink_smaxn_t *p_global,
	mlo_dynlink_param_type_t *p_type, uint8 mlinkid)
{
	uint32 ebw0, ebw1, tmp0, tmp1;
	uint8 linkid0, linkid1;
	uint8 bw0, bw1;
	bool ret = FALSE;

	wlc_mlo_dynlink_two_link_ids(p_type->eml_bitmap, &linkid0, &linkid1);
	bw0 = p_type->highest_link_bw[linkid0];
	bw1 = p_type->highest_link_bw[linkid1];

	ebw0 = p_global->ebw[linkid0];
	ebw1 = p_global->ebw[linkid1];

	tmp0 = bw0 * ebw0;
	tmp1 = bw1 * ebw1;

	if (linkid0 == mlinkid) {
		if ((bw0 <= bw1) && (tmp1 > (tmp0 + (tmp0 >> 2)))) {
			ret = TRUE;
		}
	} else {
		ASSERT(linkid1 == mlinkid);
		if ((bw1 <= bw0) && (tmp0 > (tmp1 + (tmp1 >> 2)))) {
			ret = TRUE;
		}
	}

	MLO_DYNLINK_DBG(("[%s] l0[id %d bw %d ebw %u] l1[id %d bw %d ebw %u] ret %d\n",
		__FUNCTION__, linkid0, bw0, ebw0, linkid1, bw1, ebw1, ret));
	return ret;
} /* wlc_mlo_dynlink_ebw_cond */

/**
 *
 * This function compares the bandwidths of two links in a Multi-Link Operation (MLO)
 * dynamic link configuration and determines whether the specified link has higher
 * bandwidth than the other link in the pair.
 *
 * @param wlc        Pointer to the wireless controller information structure
 * @param p_type     Pointer to the MLO dynamic link parameter structure
 * @param mlinkid    The link ID to check if it has higher bandwidth
 *
 * @return bool      Returns TRUE if the specified link (mlinkid) has higher bandwidth
 *                   than the other link in the pair, FALSE otherwise.
 *
 */
static bool
wlc_mlo_dynlink_is_higher_bw_link(wlc_info_t *wlc, mlo_dynlink_param_type_t *p_type, uint8 mlinkid)
{
	uint8 linkid0, linkid1;
	uint8 bw0, bw1;

	wlc_mlo_dynlink_two_link_ids(p_type->eml_bitmap, &linkid0, &linkid1);
	bw0 = p_type->highest_link_bw[linkid0];
	bw1 = p_type->highest_link_bw[linkid1];

	if (mlinkid == linkid0) {
	    return (bw0 > bw1);
	} else {
	    ASSERT(mlinkid == linkid1);
	    return (bw1 > bw0);
	}
}

/**
 * Write UL shadow maxn values to hardware registers
 *
 * This function writes UL shadow maxn values to hardware registers.
 * It iterates through all bandwidth indices and writes UL shadow maxn values.
 *
 * @param wlc         Pointer to wlc_info_t structure
 * @param smaxn       Pointer to shadow maxn structure containing UL values
 * @param emlsr_type  EMLSR type (0, 1, or 2)
 */
static void
wlc_mlo_dynlink_write_shadmaxn_ul(wlc_info_t *wlc, mlo_smaxn_ul_type_t *smaxn, uint8 emlsr_type)
{
	uint8 i;

	// Write UL shadow maxn values per bandwidth
	// Iterate through all bandwidth indices
	for (i = 0; i < MLO_DLS_MAX_BW_ARRAY_SZ; i++) {
		wlc_write_shmx(wlc, MX_SHMAXN_UL(wlc) +
			((i + (emlsr_type * MLO_DLS_MAX_BW_ARRAY_SZ)) * 2), smaxn->ul[i]);
	}
	MLO_DYNLINK_DBG(("[%s] emlsr_type %d [0x%x 0x%x 0x%x 0x%x 0x%x]\n",
		__FUNCTION__, emlsr_type,
		smaxn->ul[0], smaxn->ul[1], smaxn->ul[2],
		smaxn->ul[3], smaxn->ul[4]));

} /* wlc_mlo_dynlink_write_shadmaxn_ul */

static void
wlc_mlo_dynlink_write_shadmaxn(wlc_info_t *wlc, mlo_smaxn_type_t *smaxn, uint8 emlsr_type)
{
	for (uint8 i = 0; i < MLO_DLS_MAX_BW_ARRAY_SZ; i++) {
		wlc_write_shmx(wlc, MX_SHADMAXN(wlc) +
			((i + (emlsr_type * MLO_DLS_MAX_BW_ARRAY_SZ)) * 2), smaxn->dl[i].u16);
	}

	MLO_DYNLINK_DBG(("[%s] emlsr_type %d [0x%x 0x%x 0x%x 0x%x 0x%x]\n",
		__FUNCTION__, emlsr_type,
		smaxn->dl[0].u16, smaxn->dl[1].u16, smaxn->dl[2].u16,
		smaxn->dl[3].u16, smaxn->dl[4].u16));
} /* wlc_mlo_dynlink_write_shadmaxn */

void
wlc_mlo_dynlink_upd_poll_req_template(wlc_info_t *wlc)
{
	uint32 idx;
	wlc_bsscfg_t *bsscfg;
	struct scb *scb;
	struct scb_iter scbiter;
	scb_mlo_unique_info_t *smloi;
	mlo_sms_dynlink_poll_req_t *poll_req_msg;
	mlo_dynlink_poll_req_usr_t *poll_req_usr;
	uint8 i, j, linkid[2];
	mlo_sms_dynlink_smaxn_t *p_global;
	mlo_dynlink_param_local_t *p_local;
	mlo_dynlink_param_type_t *p_type;

	p_global = &wlc->mloi->dynlink_param.global;
	p_local = &wlc->mloi->dynlink_param.local;

	for (i = 0; i < WLC_MLO_TOTAL(wlc); i++) {
		poll_req_msg = &p_local->poll_req_msg_template[i];
		poll_req_msg->num_usrs = 0;
		for (j = 0; j < EMLSR_TYPE_NUM; j++) {
			p_type = &p_global->per_type_param[j];
			p_type->asymmetric_bw = FALSE;
			p_type->highest_link_bw[i] = 0;
			p_type->bw_ratio = 1;
		}
	}

	FOREACH_BSS(wlc, idx, bsscfg) {
		FOREACH_BSS_SCB(wlc->scbstate, &scbiter, bsscfg, scb) {
			if (!(smloi = wlc_get_smloi_emlsr_info(wlc, scb))) {
				continue;
			}
			if (smloi->fat_tid_bmp) {
				ASSERT(smloi->dyn_admitted);
				ASSERT(smloi->emlsr_type != EMLSR_TYPE_INVALID);
				ASSERT(smloi->dyn_linkbw[0] != MLO_DLS_LINKBW_INVALID);
				ASSERT(smloi->dyn_linkbw[1] != MLO_DLS_LINKBW_INVALID);
				if (bcm_cntsetbits(smloi->mlo_info.eml_bitmap) != 2) {
					continue;
				}
				p_type = &p_global->per_type_param[smloi->emlsr_type];
				wlc_mlo_dynlink_two_link_ids(smloi->mlo_info.eml_bitmap,
					&linkid[0], &linkid[1]);
				if (smloi->asymmetric_bw) {
					p_type->asymmetric_bw = TRUE;
					p_type->lowerbw_linkid = smloi->lowerbw_linkid;
				}

				for (i = 0; i < 2; i++) {
					poll_req_msg = &p_local->poll_req_msg_template[linkid[i]];
					ASSERT(poll_req_msg->num_usrs < MAX_DLS_EBW_USERS_PER_LINK);
					poll_req_usr =
					&poll_req_msg->per_usr_info[poll_req_msg->num_usrs++];
					poll_req_usr->emlsr_type = smloi->emlsr_type;
					poll_req_usr->mld_unit = bsscfg->mld_unit;
					bcopy(&scb->mld_addr, &poll_req_usr->mld_addr,
						sizeof(scb->mld_addr));
					p_type->highest_link_bw[linkid[i]] =
						MAX(p_type->highest_link_bw[linkid[i]],
						smloi->dyn_linkbw[i]);
					p_type->bw_ratio = MAX(smloi->bw_ratio, p_type->bw_ratio);
				}
			}
		}
	}
} /* wlc_mlo_dynlink_upd_poll_req_template */

static void
wlc_mlo_dynlink_msg_poll_req_map(wlc_info_t *wlc)
{
	mlo_sms_dynlink_smaxn_t *p_global;
	mlo_dynlink_param_local_t *p_local;
	uint8	i, txtech_bmp[EMLSR_TYPE_NUM] = {0, };
	mlo_sms_dynlink_poll_req_t *poll_req;

	ASSERT(WLC_LINKID(wlc) < WLC_MLO_TOTAL(wlc));

	p_local = &wlc->mloi->dynlink_param.local;
	poll_req = &p_local->poll_req_msg_template[WLC_LINKID(wlc)];

	wlc_mlo_dynlink_upd_txtech_bmp(wlc, poll_req, txtech_bmp);
	p_global = &wlc->mloi->dynlink_param.global;
	for (i = 0; i < EMLSR_TYPE_NUM; i++) {
		p_global->per_type_param[i].txtech_bmp |= txtech_bmp[i];
	}
	p_global->ebw[WLC_LINKID(wlc)] = wlc_mlo_dynlink_ebw_update(wlc);

	MLO_DYNLINK_DBG(("[%s] MAP POLL (%d %d %d) ebw %d\n",
		__FUNCTION__, txtech_bmp[0], txtech_bmp[1], txtech_bmp[2],
		p_global->ebw[WLC_LINKID(wlc)]));
} /* wlc_mlo_dynlink_msg_poll_req_map */

static void
wlc_mlo_dynlink_upd_txtech_bmp(wlc_info_t *wlc, mlo_sms_dynlink_poll_req_t *poll_req,
	uint8 *txtech_bmp)
{
	int i;
	wlc_bsscfg_t *bsscfg;
	scb_mlo_unique_info_t *smloi;
	struct scb *scb;

	// check if there is a mixture of both OMU and MMU.
	for (i = 0; i < poll_req->num_usrs; i++) {
		bsscfg = wlc_mlo_get_bsscfg(wlc, poll_req->per_usr_info[i].mld_unit);
		if (bsscfg) {
			scb = wlc_scbfindband(wlc, bsscfg,
				&poll_req->per_usr_info[i].mld_addr, wlc->band->bandunit);
			if (scb == NULL) {
				WL_ERROR(("[%s] scb not found\n", __FUNCTION__));
				break;
			}
			if (!(smloi = wlc_get_smloi_emlsr_info(wlc, scb))) {
				WL_ERROR(("[%s] smloi not found\n", __FUNCTION__));
				break;
			}
			if (smloi->emlsr_type == EMLSR_TYPE_INVALID) {
				WL_ERROR(("[%s] invalid emlsr type %d %d\n", __FUNCTION__,
					smloi->dyn_admitted, smloi->emlsr_type));
				break;
			}
			if (SCB_EHT_DLMIMO_ADM(scb) || SCB_UHR_DLMIMO_ADM(scb)) {
				setbit(&txtech_bmp[smloi->emlsr_type],
					MLO_DYNLINK_TXTECH_DLMIMO);
				MLO_DYNLINK_DBG(("[%s] OMU usr "MACF"\n", __FUNCTION__,
					ETHERP_TO_MACF(
					&poll_req->per_usr_info[i].mld_addr)));
			} else if (SCB_EHT_DLOFDMA_ADM(scb) || SCB_UHR_DLOFDMA_ADM(scb)) {
				setbit(&txtech_bmp[smloi->emlsr_type],
					MLO_DYNLINK_TXTECH_DLOFDMA);
				MLO_DYNLINK_DBG(("[%s] MMU usr "MACF"\n", __FUNCTION__,
					ETHERP_TO_MACF(
					&poll_req->per_usr_info[i].mld_addr)));
			} else {
				setbit(&txtech_bmp[smloi->emlsr_type],
					MLO_DYNLINK_TXTECH_DLSU);
				MLO_DYNLINK_DBG(("[%s] SU usr "MACF"\n", __FUNCTION__,
					ETHERP_TO_MACF(
					&poll_req->per_usr_info[i].mld_addr)));
			}
		}
	}
} /* wlc_mlo_dynlink_upd_txtech_bmp */

int
wlc_mlo_process_dynlink_poll_req(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint8 *param,
	int param_len, uint32 sender_linkid, uint32 info_link_id)
{
	mlo_sms_dynlink_poll_req_t *msg_req = (mlo_sms_dynlink_poll_req_t *)param;
	mlo_sms_dynlink_poll_resp_t sms_msg = {0};

	ASSERT(WLC_IS_MLC_AAP(wlc));

	wlc_mlo_dynlink_upd_txtech_bmp(wlc, msg_req, sms_msg.txtech_bmp);
	sms_msg.ebw = wlc_mlo_dynlink_ebw_update(wlc);

	wlc_mlc_cmd_send_to_wlc(wlc, MLO_MAP_LINKID, MLC_DYNLINK_POLL_RESP,
		&sms_msg, sizeof(sms_msg), WLC_LINKID(wlc));

	return BCME_OK;
} /* wlc_mlo_process_dynlink_poll_req */

// after sending POLL request, wait untill receiving all responses.
int
wlc_mlo_process_dynlink_poll_resp(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint8 *param,
	int param_len, uint32 sender_linkid, uint32 info_link_id)
{
	mlo_sms_dynlink_poll_resp_t* msg = (mlo_sms_dynlink_poll_resp_t*)param;
	mlo_dynlink_param_local_t *p_local;
	mlo_sms_dynlink_smaxn_t *p_global;
	uint8 emlsr_type;

	ASSERT(WLC_IS_MLC_MAIN(wlc));
	p_local = &wlc->mloi->dynlink_param.local;
	p_global = &wlc->mloi->dynlink_param.global;

	ASSERT(sender_linkid < WLC_MLO_TOTAL(wlc));

	if (!isbitset(p_local->poll_rx_pend_bmp, sender_linkid)) {
		WL_ERROR(("received POLL res not requested %d\n", sender_linkid));
		return BCME_ERROR;
	}

	clrbit(&p_local->poll_rx_pend_bmp, sender_linkid);
	p_global->ebw[sender_linkid] = msg->ebw;
	for (emlsr_type = 0; emlsr_type < EMLSR_TYPE_NUM; emlsr_type++) {
		p_global->per_type_param[emlsr_type].txtech_bmp |= msg->txtech_bmp[emlsr_type];
	}

	if (p_local->poll_rx_pend_bmp) {
		// wait until receiving poll res from all links
		return BCME_OK;
	}

	wlc_mlo_dynlink_upd_smaxn_map(wlc);

	return BCME_OK;
} /* wlc_mlo_process_dynlink_poll_resp */

/**
 * Main UL dynamic link selection function
 *
 * This function processes UL shadow maxn for all active EMLSR types.
 * It counts ULMU users for each band-related EMLSR type and updates
 * UL shadow maxn if the dirty flag is set.
 *
 * @param wlc Pointer to wlc_info_t structure
 */
static void
wlc_mlo_dynlink_main_ul(wlc_info_t *wlc)
{
	mlo_sms_dynlink_smaxn_t *p_global;
	mlo_dynlink_param_type_t *p_type;
	uint8 emlsr_type;

	p_global = &wlc->mloi->dynlink_param.global;

	// Process each EMLSR type
	for (emlsr_type = 0; emlsr_type < EMLSR_TYPE_NUM; emlsr_type++) {
		p_type = &p_global->per_type_param[emlsr_type];

		// check dynamic smaxn update enabled for current emlsr type
		if (!p_type->enabled) {
			continue;
		}

		// ignore non-relavent types, for now
		if (!wlc_mlo_dynlink_isband_related(wlc, emlsr_type)) {
			continue;
		}

		wlc_mlo_dynlink_count_ulmu_users(wlc, p_type, emlsr_type);
	}

	if (wlc->mloi->dynlink_param.local.upd_dirty_ulmu) {
		wlc_mlo_dynlink_upd_smaxn_map_ul(wlc);
		wlc->mloi->dynlink_param.local.upd_dirty_ulmu = FALSE;
	}
} /* wlc_mlo_dynlink_main_ul */

/**
 * Send UL shadow maxn info to other links for all EMLSR types
 *
 * This function sends UL shadow maxn information to all AAPs (Auxiliary APs).
 * It copies the global structure containing all EMLSR types and sends it via
 * MLC messaging to synchronize UL shadow maxn values across all links.
 *
 * @param wlc Pointer to wlc_info_t structure
 */
static void
wlc_mlo_dynlink_upd_smaxn_map_ul(wlc_info_t *wlc)
{
	mlo_sms_dynlink_smaxn_t *p_global;
	mlo_sms_dynlink_smaxn_t sms_msg;
	uint linkid;
	/* Skip while override is active; hardware already holds the frozen values. */
	if (wlc->mloi->dynlink_param.mlo_dls_smaxn != MLO_DLS_EN) {
		return;
	}
	p_global = &wlc->mloi->dynlink_param.global;

	// Copy the entire global structure containing all EMLSR types
	// bmp_ul_emlsr_maxbw is already included in per_type_param
	(void)memcpy_s(&sms_msg, sizeof(sms_msg), p_global, sizeof(*p_global));

	FOREACH_MLO_AAP(wlc->mlc_dev, linkid) {
		wlc_mlc_cmd_send_to_wlc(wlc, linkid, MLC_DYNLINK_SMAXN_UL,
			&sms_msg, sizeof(sms_msg), WLC_LINKID(wlc));
	}
	// update smaxn and write on local shmx
	wlc_mlo_dynlink_upd_smaxn_ulmu(wlc, p_global);
} /* wlc_mlo_dynlink_upd_smaxn_map_ul */

/**
 * Process received UL shadow maxn message from MAP (AAP side)
 *
 * This function processes the UL shadow maxn message received from MAP (Main AP).
 * It is called by AAP when receiving MLC_DYNLINK_SMAXN_UL message.
 * Similar to wlc_mlo_process_dynlink_smaxn for DL.
 *
 * @param wlc          Pointer to wlc_info_t structure
 * @param cfg          Pointer to wlc_bsscfg_t structure
 * @param param        Pointer to message data
 * @param param_len    Length of message data
 * @param sender_linkid Link ID of the sender
 * @param info_link_id Link ID for info
 *
 * @return BCME_OK on success, BCME_ERROR on failure
 */
int
wlc_mlo_process_dynlink_smaxn_ul(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint8 *param,
    int param_len, uint32 sender_linkid, uint32 info_link_id)
{
	mlo_sms_dynlink_smaxn_t *p_global = (mlo_sms_dynlink_smaxn_t *)param;

	ASSERT(WLC_IS_MLC_AAP(wlc));
	if (wlc->mloi->dynlink_param.mlo_dls_smaxn != MLO_DLS_EN) {
		return BCME_OK;
	}
	wlc_mlo_dynlink_upd_smaxn_ulmu(wlc, p_global);

	return BCME_OK;
} /* wlc_mlo_process_dynlink_smaxn_ul */

/* Share p_global info among all links,
 * and then each link will call wlc_mlo_dynlink_upd_smaxn().
 */
static void
wlc_mlo_dynlink_upd_smaxn_map(wlc_info_t *wlc)
{
	mlo_sms_dynlink_smaxn_t *p_global;
	mlo_sms_dynlink_smaxn_t sms_msg;
	uint linkid;
	/* Freeze: skip MLC to AAPs and local SHMX write while override is active. */
	if (wlc->mloi->dynlink_param.mlo_dls_smaxn != MLO_DLS_EN) {
		return;
	}
	p_global = &wlc->mloi->dynlink_param.global;

	(void)memcpy_s(&sms_msg, sizeof(sms_msg), p_global, sizeof(*p_global));

	FOREACH_MLO_AAP(wlc->mlc_dev, linkid) {
		wlc_mlc_cmd_send_to_wlc(wlc, linkid, MLC_DYNLINK_SMAXN,
			&sms_msg, sizeof(sms_msg), WLC_LINKID(wlc));
	}
	// update smaxn and write on local shmx
	wlc_mlo_dynlink_upd_smaxn(wlc, p_global);
} /* wlc_mlo_dynlink_upd_smaxn_map */

int
wlc_mlo_process_dynlink_smaxn(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint8 *param,
	int param_len, uint32 sender_linkid, uint32 info_link_id)
{
	mlo_sms_dynlink_smaxn_t *p_global = (mlo_sms_dynlink_smaxn_t *)param;

	ASSERT(WLC_IS_MLC_AAP(wlc));
	if (wlc->mloi->dynlink_param.mlo_dls_smaxn != MLO_DLS_EN) {
		return BCME_OK;
	}
	wlc_mlo_dynlink_upd_smaxn(wlc, p_global);

	return BCME_OK;

} /* wlc_mlo_process_dynlink_smaxn */

static void
wlc_mlo_dynlink_upd_smaxn_asymetric_bw(wlc_info_t *wlc, mlo_sms_dynlink_smaxn_t *p_global,
	mlo_dynlink_param_type_t *p_type, mlo_smaxn_type_t *smaxn, uint8 highest_bw)
{

	uint8 mlinkid = WLC_LINKID(wlc);
	uint8 olinkid UNUSED_VAR = __builtin_ctz(p_type->eml_bitmap & ~NBITVAL(mlinkid));

	// lower bw link
	if (wlc_mlo_dynlink_ebw_cond(wlc, p_global, p_type, mlinkid)) {
		if (p_type->num_fat_emlsr <= 4) {
			ASSERT((p_type->lowerbw_linkid == mlinkid) ||
				(p_type->lowerbw_linkid == olinkid));
			if (p_type->lowerbw_linkid == mlinkid) {
				if (p_type->bw_ratio == 2) {
					smaxn->dl[highest_bw].mmu = 1;
				} else {
					smaxn->dl[highest_bw].mmu =
					    (p_type->num_fat_emlsr == 4) ? 1: 0;
				}
			}
		} else {
			smaxn->dl[highest_bw].mmu = p_type->num_fat_emlsr - 1;
		}
	} else {
	// higher bw link
		if (p_type->num_fat_emlsr <= 4) {
			if (p_type->bw_ratio == 2) {
				smaxn->dl[highest_bw].mmu = p_type->num_fat_emlsr - 1;
			} else {
				smaxn->dl[highest_bw].mmu = MIN(p_type->num_fat_emlsr, 3);
			}
		} else {
			smaxn->dl[highest_bw].mmu = p_type->num_fat_emlsr - 1;
		}
	}
} /* wlc_mlo_dynlink_upd_smaxn_asymetric_bw */

// calculate the shadow maxn based on p_global info.
static void
wlc_mlo_dynlink_upd_smaxn(wlc_info_t *wlc, mlo_sms_dynlink_smaxn_t *p_global)
{
	uint8 highest_bw, lowest_bw, active_bw_bmp, num_active_bw, emlsr_type;
	mlo_dynlink_param_local_t *p_local;
	mlo_dynlink_param_type_t *p_type;
	mlo_smaxn_type_t smaxn_prev, *smaxn;
	uint8 mlinkid, olinkid;
	mlo_dynlink_param_t *p_dynlink;
	bool txtech_gen;

	p_dynlink = &wlc->mloi->dynlink_param;
	p_local = &wlc->mloi->dynlink_param.local;
	wlc->mloi->dynlink_param.global.tot_num_emlsr = p_global->tot_num_emlsr;

	/* DOWNLINK */
	for (emlsr_type = 0; emlsr_type < EMLSR_TYPE_NUM; emlsr_type++) {
		txtech_gen = FALSE;
		p_type = &p_global->per_type_param[emlsr_type];
		if (!p_type->enabled || (p_type->num_emlsr == 0)) {
			continue;
		}
		// ignore non-relavent types, for now
		if (!wlc_mlo_dynlink_isband_related(wlc, emlsr_type)) {
			continue;
		}

		ASSERT(isbitset(p_type->eml_bitmap, WLC_LINKID(wlc)));
		mlinkid = WLC_LINKID(wlc);
		olinkid = __builtin_ctz(p_type->eml_bitmap & ~NBITVAL(mlinkid));

		smaxn = &p_local->smaxn[emlsr_type];
		memcpy(&smaxn_prev, smaxn, sizeof(mlo_smaxn_type_t));

		/* special handling for 2g blocking feature */
		if ((p_dynlink->block_2g_emlsr == TRUE) && (p_type->has_2g)) {
			if (wlc->band->bandtype == WLC_BAND_2G) {
				bzero(smaxn, sizeof(mlo_smaxn_type_t));
			} else {
				memset(smaxn, 0xff, sizeof(mlo_smaxn_type_t));
			}
			goto upd_smaxn_type_end;
		}
		memset(smaxn, 0xff, sizeof(mlo_smaxn_type_t));

		active_bw_bmp = p_type->bmp_fat_emlsr_maxbw;
		num_active_bw = bcm_cntsetbits(active_bw_bmp);

		if (num_active_bw == 0) {
			ASSERT(p_type->num_fat_emlsr == 0);
			goto upd_smaxn_type_end;
		}
		// finds the left most set bit, i.e., the highest bw index
		highest_bw = 31 - __builtin_clz(active_bw_bmp);

		if (num_active_bw == 1) {
			if (p_type->num_fat_emlsr == 1) {
				if (wlc_mlo_dynlink_ebw_cond(wlc, p_global, p_type,
					mlinkid)) {
					smaxn->dl[highest_bw].u16 = 0;
				}
			} else if (p_type->num_fat_emlsr >= 2) {
				smaxn->dl[highest_bw].su_omu = p_type->num_fat_emlsr - 1;
				// mmu split for both symmetric and asymmetric bw case to have the
				// below setting regardless of tx tech on other link
				// asymmetric bw
				if (p_type->asymmetric_bw) {
					wlc_mlo_dynlink_upd_smaxn_asymetric_bw(wlc,
						p_global, p_type, smaxn, highest_bw);
				} else {
					// symmetric bw
					if (p_type->num_fat_emlsr >= 4) {
						smaxn->dl[highest_bw].mmu =
							p_type->num_fat_emlsr - 2;
					} else {
						smaxn->dl[highest_bw].mmu =
							p_type->num_fat_emlsr - 1;
					}
				}
				if (bcm_cntsetbits(p_type->txtech_bmp) > 1) {
					txtech_gen = TRUE;
				}
			}
		} else {
			int X;
			lowest_bw = __builtin_ctz(active_bw_bmp);
			X = p_type->num_fat_emlsr - 2 * p_type->num_fat_emlsr_maxbw[highest_bw];

			while (active_bw_bmp) {
				uint16 i, maxn_high, maxn_low;
				i = __builtin_ctz(active_bw_bmp);
				active_bw_bmp &= ~NBITVAL(i);

				if (i == highest_bw) {
					maxn_high = 0xff;
					maxn_low = 0;
				} else if ((i == lowest_bw) && (num_active_bw > 2)) {
					maxn_high = MAX(0, (X-4));
					maxn_low = 0xff;
				} else {
					maxn_high = MAX(0, (X-2));
					maxn_low = 0xff;
				}

				if (p_type->asymmetric_bw) {
					ASSERT((p_type->lowerbw_linkid == mlinkid) ||
						(p_type->lowerbw_linkid == olinkid));
					if (p_type->lowerbw_linkid == mlinkid) {
						smaxn->dl[i].su_omu = maxn_low;
						smaxn->dl[i].mmu = maxn_low;
					} else {
						smaxn->dl[i].su_omu = maxn_high;
						smaxn->dl[i].mmu = maxn_high;
					}
				} else {
					if (mlinkid < olinkid) {
						smaxn->dl[i].su_omu = maxn_low;
						smaxn->dl[i].mmu = maxn_low;
					} else {
						smaxn->dl[i].su_omu = maxn_high;
						smaxn->dl[i].mmu = maxn_high;
					}
				}
			}
		}
upd_smaxn_type_end:
		MLO_DYNLINK_DBG(("[%s] type %d, num %d[%d %d %d %d %d], bw_bmp 0x%x "
			"asym %d lowbw_lid %d txtech_bmp 0x%x bw ratio %d\n",
			__FUNCTION__, emlsr_type, p_type->num_fat_emlsr,
			p_type->num_fat_emlsr_maxbw[0], p_type->num_fat_emlsr_maxbw[1],
			p_type->num_fat_emlsr_maxbw[2], p_type->num_fat_emlsr_maxbw[3],
			p_type->num_fat_emlsr_maxbw[4], p_type->bmp_fat_emlsr_maxbw,
			p_type->asymmetric_bw, p_type->lowerbw_linkid, p_type->txtech_bmp,
			p_type->bw_ratio));

		if (memcmp(&smaxn_prev, smaxn, sizeof(smaxn_prev))) {
			// if any smaxn is changed, update shmx
			wlc_mlo_dynlink_write_shadmaxn(wlc, smaxn, emlsr_type);
			if (txtech_gen) {
				p_local->smaxn_gen_txtech_cnt++;
			}
			p_local->smaxn_gen_cnt++;
		}
	}
} /* wlc_mlo_dynlink_upd_smaxn */

// update the average txtime and return if the txtime crossed the threshold or not
bool
wlc_mlo_dynlink_update_txtime(wlc_info_t *wlc, scb_mlo_unique_info_t *smloi,
	struct scb *scb, uint8 tid, uint32 txtime, bool moving_avg)
{
	uint32 txtime_prev;
	bool anytid_fat_changed = FALSE, anytid_fat_before, anytid_fat_after;
	mlo_dynlink_param_type_t *p_type;

	if (!smloi->dyn_admitted) {
		return FALSE;
	};

	ASSERT(smloi->emlsr_type != EMLSR_TYPE_INVALID);

	txtime_prev = smloi->txtime_ma[tid];
#ifdef WL_LSAD
	/* Skip eMLSR dynlink split logic for SCBs with an active DL LSA flow on BE/BK TIDs.
	 * If this SCB was previously counted as fat, reset state now so it is no
	 * longer included in the smaxN computation.
	 */
	if ((wlc_lsa_get_dl_configured_tid_bitmap(wlc, scb) & MLO_LISA_TID_BMP)) {
		smloi->txtime_ma[tid] = 0;
	} else
#endif /* WL_LSAD */
	if (moving_avg) {
		UPDATE_MOVING_AVG(&smloi->txtime_ma[tid], txtime, MLO_TXTIME_MA_ALPHA);
	} else {
		smloi->txtime_ma[tid] = txtime;
	}
	// UP:   any traffic (prev==0, ma>0) marks the user fat - threshold not used for increment
	// DOWN: user goes fully idle via the 1.5 s decay path (prev>0, ma==0)
	if (((txtime_prev == 0) &&
		(smloi->txtime_ma[tid] > 0)) ||
		((txtime_prev > 0) &&
		(smloi->txtime_ma[tid] == 0))) {

		p_type = &wlc->mloi->dynlink_param.global.per_type_param[smloi->emlsr_type];
		anytid_fat_before = (bool)smloi->fat_tid_bmp;
		if (smloi->txtime_ma[tid] > 0) {
			setbit(&smloi->fat_tid_bmp, tid);
		} else {
			clrbit(&smloi->fat_tid_bmp, tid);
		}
		anytid_fat_after = (bool)smloi->fat_tid_bmp;
		anytid_fat_changed = (anytid_fat_before != anytid_fat_after);

		if (anytid_fat_changed) {
			if (!anytid_fat_before && anytid_fat_after) {
				wlc_mlo_dynlink_incr_fat_emlsr(wlc, p_type, smloi);
			} else if (anytid_fat_before && !anytid_fat_after) {
				wlc_mlo_dynlink_decr_fat_emlsr(wlc, p_type, smloi);
			}
		}
	}
	return anytid_fat_changed;
} /* wlc_mlo_dynlink_update_txtime */

static void
wlc_mlo_dynlink_decay_hofdelay(wlc_info_t *wlc)
{
	uint32 cur_time;
	mlo_dynlink_param_local_t *p_local;

	p_local = &wlc->mloi->dynlink_param.local;
	cur_time = (uint32)OSL_SYSUPTIME_US();

	if ((uint32)(cur_time - p_local->hofdelay_ts) > 1000000) {
		UPDATE_MOVING_AVG(&p_local->hofdelay_ma, 0, HOF_DELAY_ALPHA);
	}
} /* wlc_mlo_dynlink_decay_hofdelay */

/* apply decaying factor on the average txtime
 * set it to zero when the user has been idle for more than 1.5 second
 */
static bool
wlc_mlo_dynlink_decay_txdur(wlc_info_t *wlc)
{
	uint8 tid;
	uint32 idx;
	wlc_bsscfg_t *bsscfg;
	struct scb *scb;
	struct scb_iter scbiter;
	scb_mlo_unique_info_t *smloi;
	uint32 cur_time;
	bool anytid_fat_changed = 0;

	cur_time = (uint32)OSL_SYSUPTIME_US();
	FOREACH_BSS(wlc, idx, bsscfg) {
		FOREACH_BSS_SCB(wlc->scbstate, &scbiter, bsscfg, scb) {
			if (SCB_MLO_CAP(scb)) {
				if (!(smloi = wlc_get_smloi_emlsr_info(wlc, scb))) {
					continue;
				}
				for (tid = 0; tid < MAX_DYNLINK_PRIO; tid++) {
					// apply decaying factor on the txtime_ma when not txing.
					// More sophisticated decaying scheme to be done later
					if ((uint32)(cur_time - smloi->prev_txtime_ts[tid]) >
						1500000 /* 1.5 seconds (1500000 = 0x16e360) */) {
					anytid_fat_changed |=
						wlc_mlo_dynlink_update_txtime(wlc,
							smloi, scb, tid, 0, FALSE);
					}
				}
			}
		}
	}
	return anytid_fat_changed;
} /* wlc_mlo_dynlink_decay_txdur */

void
wlc_mlo_dyn_hofdelay_upd(wlc_info_t *wlc, wlc_txs_t *txs, wlc_txs_rtc_t *rtc)
{
	mlo_dynlink_param_local_t *p_local;
	d11txsts_t *d11txsts = TX_STATUS_RTC_GET_D11_TXS(rtc);
	uint32 hofdelay;

	hofdelay = D11TXSTS_MEDACC_DELAY(wlc->pub->corerev, d11txsts, TRUE) * D11TXSTS_DELAY_FACTOR;
	if (!TXS_IS_MLO_RATESEL(txs) ||
		D11TXSTS_MBURST(wlc->pub->corerev, d11txsts, TRUE) ||
		(D11TXSTS_MR_MPDU_TX(wlc->pub->corerev, d11txsts) == 0)) {
		// ignore the medium access delay from framebursted packets
		return;
	}
	p_local = &wlc->mloi->dynlink_param.local;
	UPDATE_MOVING_AVG(&p_local->hofdelay_ma, hofdelay, HOF_DELAY_ALPHA);
	p_local->hofdelay_ts = (uint32)OSL_SYSUPTIME_US();
} /* wlc_mlo_dyn_hofdelay_upd */

void
wlc_mlo_scb_dotxstatus(wlc_info_t *wlc, struct scb *scb, wlc_txs_t *txs, wlc_txs_rtc_t *rtc,
	void *p, uint8 tid)
{
	scb_mlo_unique_info_t *smloi;
	uint32 txtime;
	d11txsts_t *d11txsts = TX_STATUS_RTC_GET_D11_TXS(rtc);
	mlo_dynlink_param_type_t *p_type;
	uint8 linkid, link_id0, link_id1;

	if (!TXS_IS_MLO_NCONS(txs)) {
		return;
	}

	if (tid >= MAX_DYNLINK_PRIO) {
		return;
	}

	if (!wlc->mloi->dynlink_param.enabled) {
		return;
	}

	if (!(smloi = wlc_get_smloi_emlsr_info(wlc, scb))) {
		return;
	}

	if (!smloi->dyn_admitted) {
		wlc->mloi->dynlink_param.local.type_invalid_cnt++;
		return;
	}

	ASSERT(smloi->emlsr_type != EMLSR_TYPE_INVALID);
	p_type = &wlc->mloi->dynlink_param.global.per_type_param[smloi->emlsr_type];
	if (!p_type->enabled) {
		return;
	}

	linkid = D11TXSTS_MN_LINKID(wlc->pub->corerev, d11txsts);
	ASSERT(linkid < WLC_MLO_TOTAL(wlc));

	if ((bcm_cntsetbits(smloi->mlo_info.eml_bitmap) != 2) ||
		!isbitset(smloi->mlo_info.eml_bitmap, linkid)) {
		// the second condition is possible when doing 5g+6g emlsr and with 2g str together
		// ignore the txstatus coming from the non-emlsr link
		return;
	}
	ASSERT(smloi->dyn_linkbw[0] != MLO_DLS_LINKBW_INVALID);
	ASSERT(smloi->dyn_linkbw[1] != MLO_DLS_LINKBW_INVALID);

	wlc_mlo_dynlink_two_link_ids(smloi->mlo_info.eml_bitmap, &link_id0, &link_id1);
	txtime = D11TXSTS_MN_TXDUR(wlc->pub->corerev, d11txsts);
	// normalize txtime based on the 20Mhz bandwidth
	if (link_id0 == linkid) {
		txtime <<= smloi->dyn_linkbw[0];
	} else {
		ASSERT(link_id1 == linkid);
		txtime <<= smloi->dyn_linkbw[1];
	}
	txtime = MIN(txtime, 5400);	// limit to 5.4ms
	smloi->prev_txtime_ts[tid] = (uint32)OSL_SYSUPTIME_US();

	if (wlc_mlo_dynlink_update_txtime(wlc, smloi, scb, tid, txtime, TRUE)) {
		// if txdur crossed the threshold, call main function
		wlc_mlo_dynlink_main(wlc, FALSE);
	}
} /* wlc_mlo_scb_dotxstatus */

int
wlc_mlo_process_dynlink_admit(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint8 *param,
	int param_len, uint32 sender_linkid, uint32 info_link_id)
{
	scb_t *scb;
	scb_mlo_unique_info_t *smloi;
	mlo_sms_dynlink_admit_t *msg = (mlo_sms_dynlink_admit_t *)param;

	scb = wlc_scbfindband(wlc, cfg, &(msg->mld_addr), wlc->band->bandunit);
	if (!(smloi = wlc_get_smloi_emlsr_info(wlc, scb))) {
		return BCME_ERROR;
	}

	smloi->dyn_linkbw[0] = msg->dyn_linkbw[0];
	smloi->dyn_linkbw[1] = msg->dyn_linkbw[1];
	smloi->dyn_admitted = TRUE;
	smloi->max_link_bw = msg->max_link_bw;
	wlc_ratelinkmem_update_link_entry(wlc, scb);

	return BCME_OK;
} /* wlc_mlo_process_dynlink_admit */

static void
wlc_mlo_dynlink_upd_smaxn_asymmetric_bw_ulmu(wlc_info_t *wlc, mlo_sms_dynlink_smaxn_t *p_global,
	mlo_dynlink_param_type_t *p_type, mlo_smaxn_ul_type_t *smaxn, uint8 highest_bw)
{
	uint8 mlinkid = WLC_LINKID(wlc);
	uint8 olinkid UNUSED_VAR = __builtin_ctz(p_type->eml_bitmap & ~NBITVAL(mlinkid));

	// Determine if current link is higher bandwidth for this EMLSR type
	uint8 is_higher_bw_link = wlc_mlo_dynlink_is_higher_bw_link(wlc, p_type, WLC_LINKID(wlc));

	if (is_higher_bw_link) {
		// higher bw link
		if (p_type->num_ulemlsr <= 4) {
			if (p_type->bw_ratio == 2) {
				smaxn->ul[highest_bw] = MAX(p_type->num_ulemlsr - 1, 1);
			} else {
				smaxn->ul[highest_bw] = MIN(p_type->num_ulemlsr, 3);
			}
		} else {
			smaxn->ul[highest_bw] = p_type->num_ulemlsr - 2;
		}
	} else {
		// lower bw link
		if (p_type->num_ulemlsr <= 4) {
			ASSERT((p_type->lowerbw_linkid == mlinkid) ||
				(p_type->lowerbw_linkid == olinkid));
			if (p_type->lowerbw_linkid == mlinkid) {
				smaxn->ul[highest_bw] = 1;
			}
		} else {
			smaxn->ul[highest_bw] = p_type->num_ulemlsr - 2;
		}
	}
}

/**
 * Count ULMU users per bandwidth for a specific EMLSR type
 *
 * This function iterates through all SCBs and counts ULMU users per bandwidth
 * for the specified EMLSR type. It uses max_link_bw from scb_mlo_unique_info_t
 * to determine the bandwidth index and updates the per-type structure with
 * the counts and bitmap of active bandwidths.
 *
 * @param wlc        Pointer to wlc_info_t structure
 * @param p_type     Pointer to EMLSR type parameter structure
 * @param emlsr_type EMLSR type (0, 1, or 2) to count users for
 */
static void
wlc_mlo_dynlink_count_ulmu_users(wlc_info_t *wlc,
	mlo_dynlink_param_type_t *p_type, uint8 emlsr_type)
{
	uint32 idx;
	wlc_bsscfg_t *bsscfg;
	struct scb *scb;
	struct scb_iter scbiter;
	wlc_mlo_info_t *mloi;
	scb_mlo_unique_info_t *smloi;
	int16 amt_idx;
	uint8 bw_index, num_ulemlsr = 0;
	uint8 num_ulemlsr_per_bw[MLO_DLS_MAX_BW_ARRAY_SZ] = {0};

	p_type->bmp_ul_emlsr_maxbw = 0;
	if (wlc->wdog_chg_enab) {
		mloi = wlc->mloi;
		if (!bcm_bitcount(mloi->sta_bmp, (CEIL(AMT_SIZE(wlc->pub->corerev), NBBY)))) {
			return;
		}

		for ((amt_idx = AMT_SIZE(wlc->pub->corerev) - 1); amt_idx >= 0; --amt_idx) {
			if (!isset(mloi->sta_bmp, amt_idx)) {
				continue;
			}

			scb = wlc_get_scb_using_ratelinkmem_idx(wlc, amt_idx);
			if (!scb) {
				continue;
			}
			if (!(smloi = wlc_get_smloi_emlsr_info(wlc, scb))) {
				continue;
			}
			if (SCB_EHT_ULMU_ADM(scb) && (smloi->emlsr_type == emlsr_type)) {
				// Use max_link_bw from scb_mlo_unique_info_t
				bw_index = smloi->max_link_bw;
				if (bw_index < MLO_DLS_MAX_BW_ARRAY_SZ) {
					num_ulemlsr++;
					num_ulemlsr_per_bw[bw_index]++;
					// set bw bitmap in per-type structure
					setbit(&p_type->bmp_ul_emlsr_maxbw, bw_index);
				}
			}
		}
	} else {
		// Count ULMU users per bandwidth for this EMLSR type
		FOREACH_BSS(wlc, idx, bsscfg) {
			FOREACH_BSS_SCB(wlc->scbstate, &scbiter, bsscfg, scb) {
				if (!(smloi = wlc_get_smloi_emlsr_info(wlc, scb))) {
					continue;
				}
				if (SCB_EHT_ULMU_ADM(scb) && (smloi->emlsr_type == emlsr_type)) {
					// Use max_link_bw from scb_mlo_unique_info_t
					bw_index = smloi->max_link_bw;
					if (bw_index < MLO_DLS_MAX_BW_ARRAY_SZ) {
						num_ulemlsr++;
						num_ulemlsr_per_bw[bw_index]++;
						// set bw bitmap in per-type structure
						setbit(&p_type->bmp_ul_emlsr_maxbw, bw_index);
					}
				}
			}
		}
	}
	if (num_ulemlsr != p_type->num_ulemlsr ||
		memcmp(num_ulemlsr_per_bw,
			p_type->num_ulemlsr_per_bw, sizeof(num_ulemlsr_per_bw))) {
		p_type->num_ulemlsr = num_ulemlsr;
		(void)memcpy_s(p_type->num_ulemlsr_per_bw,
			sizeof(num_ulemlsr_per_bw),
			num_ulemlsr_per_bw, sizeof(num_ulemlsr_per_bw));
		wlc->mloi->dynlink_param.local.upd_dirty_ulmu = TRUE;
	}

} /* wlc_mlo_dynlink_count_ulmu_users */

/**
 * Update UL shadow maxn for all EMLSR types
 *
 * This function calculates UL shadow maxn values for all active EMLSR types.
 * It counts ULMU users per bandwidth using max_link_bw from scb_mlo_unique_info_t,
 * sets the bitmap for active bandwidths, and calculates UL shadow maxn values.
 *
 * @param wlc Pointer to wlc_info_t structure
 */
static void
wlc_mlo_dynlink_upd_smaxn_ulmu(wlc_info_t *wlc, mlo_sms_dynlink_smaxn_t *p_global)
{
	mlo_dynlink_param_local_t *p_local;
	mlo_dynlink_param_type_t *p_type;
	mlo_smaxn_ul_type_t *smaxn, smaxn_prev;
	uint8 emlsr_type, highest_bw, active_bw_bmp, num_active_bw, ul_asym_unequal;

	p_local = &wlc->mloi->dynlink_param.local;
	ul_asym_unequal = wlc->mloi->dynlink_param.ul_asym_unequal;

	// Process each EMLSR type
	for (emlsr_type = 0; emlsr_type < EMLSR_TYPE_NUM; emlsr_type++) {
		p_type = &p_global->per_type_param[emlsr_type];

		if (!p_type->enabled || p_type->num_emlsr == 0) {
			continue;  // Skip inactive EMLSR types
		}
		// ignore non-relavent types, for now
		if (!wlc_mlo_dynlink_isband_related(wlc, emlsr_type)) {
			continue;
		}

		smaxn = &p_local->smaxn_ul[emlsr_type];
		(void)memcpy_s(&smaxn_prev, sizeof(smaxn_prev), smaxn, sizeof(*smaxn));
		(void)memset_s(smaxn, sizeof(mlo_smaxn_ul_type_t), 0xff,
			sizeof(mlo_smaxn_ul_type_t));

		active_bw_bmp = p_type->bmp_ul_emlsr_maxbw;
		num_active_bw = bcm_cntsetbits(active_bw_bmp);

		if (num_active_bw == 0) {
			ASSERT(p_type->num_ulemlsr == 0);
			goto upd_smaxn_ul_type_end;
		}
		// finds the left most set bit, i.e., the highest bw index
		highest_bw = 31 - __builtin_clz(active_bw_bmp);

		if (ul_asym_unequal && p_type->asymmetric_bw) {
			// asymmetric bw
			wlc_mlo_dynlink_upd_smaxn_asymmetric_bw_ulmu(wlc,
					p_global, p_type, smaxn, highest_bw);
		} else {
			// symmetric bw
			if (p_type->num_ulemlsr >= 4) {
				smaxn->ul[highest_bw] =
					p_type->num_ulemlsr - 2;
			} else {
				// ensure shad maxn never goes to 0
				smaxn->ul[highest_bw] =
					MAX(p_type->num_ulemlsr - 1, 1);
			}
		}
upd_smaxn_ul_type_end:
		MLO_DYNLINK_DBG(("[%s] type %d, num %d[%d %d %d %d %d], bw_bmp 0x%x "
			"asym %d lowbw_lid %d txtech_bmp 0x%x\n",
			__FUNCTION__, emlsr_type, p_type->num_ulemlsr,
			p_type->num_ulemlsr_per_bw[0], p_type->num_ulemlsr_per_bw[1],
			p_type->num_ulemlsr_per_bw[2], p_type->num_ulemlsr_per_bw[3],
			p_type->num_ulemlsr_per_bw[4], p_type->bmp_ul_emlsr_maxbw,
			p_type->asymmetric_bw, p_type->lowerbw_linkid, p_type->txtech_bmp));

		if (memcmp(&smaxn_prev, smaxn, sizeof(mlo_smaxn_ul_type_t))) {
			// if any smaxn is changed, update shmx
			wlc_mlo_dynlink_write_shadmaxn_ul(wlc, smaxn, emlsr_type);
		}
	}

} /* wlc_mlo_dynlink_upd_smaxn_ulmu */

void
wlc_mlo_dynlink_param_init(wlc_info_t *wlc)
{
	uint32 cur_time;
	uint8 emlsr_type;
	mlo_dynlink_param_t *p_dynlink = &wlc->mloi->dynlink_param;

	for (emlsr_type = 0; emlsr_type < EMLSR_TYPE_NUM; emlsr_type++) {
		p_dynlink->global.per_type_param[emlsr_type].enabled = TRUE;
		memset(p_dynlink->local.smaxn[emlsr_type].dl, 0xff,
			sizeof(mlo_smaxn_dl_type_t) * MLO_DLS_MAX_BW_ARRAY_SZ);
		memset(p_dynlink->local.smaxn_ul[emlsr_type].ul, 0xff,
			sizeof(uint16) * MLO_DLS_MAX_BW_ARRAY_SZ);
	}
	p_dynlink->mlo_dls_smaxn = MLO_DLS_EN;
	cur_time = (uint32)OSL_SYSUPTIME_US();
	p_dynlink->local.last_updated_ts = cur_time;
	p_dynlink->local.hofdelay_ts = cur_time;
	p_dynlink->local.stats_ts = cur_time;
	p_dynlink->local.last_upd_intvl = 50000;	// 50 ms
	wlc_bmac_mhf(wlc->hw, MXHF3, (MXHF3_EMLSR_EBW_EN | MXHF3_EMLSR_DIS),
		(wlc->mloi->dynlink_param.enabled) ?
		MXHF3_EMLSR_EBW_EN : MXHF3_EMLSR_DIS, WLC_BAND_ALL);
} /* wlc_mlo_dynlink_param_init */

/**
 * Handler for 'mlo_dyn_smaxn' IOVAR.
 *
 * val == MLO_DLS_EN (0xFF): Resumes the dynamic link selection algorithm.
 * val = 0..254:             Freezes all smaxn fields (all EMLSR types, all BW, DL+UL) at val.
 */
int
wlc_mlo_dyn_smaxn_iovar(wlc_info_t *wlc, uint8 val)
{
	mlo_dynlink_param_t *p_dynlink = &wlc->mloi->dynlink_param;
	mlo_dynlink_param_local_t *p_local = &p_dynlink->local;
	uint8 emlsr_type, bw_idx;

	if (val == MLO_DLS_EN) {
		p_dynlink->mlo_dls_smaxn = MLO_DLS_EN;
		if (WLC_IS_MLC_MAIN(wlc)) {
			p_local->upd_dirty       = TRUE;
			p_local->upd_dirty_ulmu  = TRUE;
		}
		MLO_DYNLINK_DBG(("[%s] smaxn override cleared on link %d\n",
			__FUNCTION__, WLC_LINKID(wlc)));
		return BCME_OK;
	}

	/* Apply val to all EMLSR types, all BW indices, DL and UL. */
	for (emlsr_type = 0; emlsr_type < EMLSR_TYPE_NUM; emlsr_type++) {
		for (bw_idx = 0; bw_idx < MLO_DLS_MAX_BW_ARRAY_SZ; bw_idx++) {
			p_local->smaxn[emlsr_type].dl[bw_idx].su_omu = val;
			p_local->smaxn[emlsr_type].dl[bw_idx].mmu    = val;
			p_local->smaxn_ul[emlsr_type].ul[bw_idx]     = val;
		}
		wlc_mlo_dynlink_write_shadmaxn(wlc,
			&p_local->smaxn[emlsr_type], emlsr_type);
		wlc_mlo_dynlink_write_shadmaxn_ul(wlc,
			&p_local->smaxn_ul[emlsr_type], emlsr_type);
	}
	p_dynlink->mlo_dls_smaxn = val;
	MLO_DYNLINK_DBG(("[%s] smaxn override: link %d value %u (all types/BW/DL+UL)\n",
		__FUNCTION__, WLC_LINKID(wlc), val));
	return BCME_OK;
} /* wlc_mlo_dyn_smaxn_iovar */

static bool
wlc_mlo_dynlink_add_emlsr(wlc_info_t *wlc, wlc_bsscfg_t *cfg,
	scb_t *scb, scb_mlo_unique_info_t *smloi)
{
	bss_mlo_unique_info_t *bmloi = BSS_MLO_CUBBY(wlc->mloi, cfg);
	uint8 eml_bitmap, link_id0, link_id1, link_bw0, link_bw1, max_link_bw, emlsr_type;
	mlo_dynlink_param_type_t *p_type;
	mlo_sms_dynlink_admit_t sms_msg;
	bool ret = FALSE;

	eml_bitmap = smloi->mlo_info.eml_bitmap;
	emlsr_type = wlc_mlo_dynlink_eml_bitmap_to_type(eml_bitmap);
	ASSERT(smloi->emlsr_type != EMLSR_TYPE_INVALID);
	p_type = &wlc->mloi->dynlink_param.global.per_type_param[emlsr_type];

	wlc->mloi->dynlink_param.global.tot_num_emlsr++;
	wlc_mlo_dynlink_two_link_ids(eml_bitmap, &link_id0, &link_id1);
	link_bw0 = smloi->rate_amsdu_info[link_id0].link_bw;
	ASSERT(link_bw0 > 0);
	link_bw1 = smloi->rate_amsdu_info[link_id1].link_bw;
	ASSERT(link_bw1 > 0);

	smloi->dyn_linkbw[0] = link_bw0 - BW_20MHZ;
	smloi->dyn_linkbw[1] = link_bw1 - BW_20MHZ;
	max_link_bw = MAX(smloi->dyn_linkbw[0], smloi->dyn_linkbw[1]);
	smloi->max_link_bw = max_link_bw;
	smloi->asymmetric_bw = (link_bw0 != link_bw1);
	if (smloi->asymmetric_bw) {
		smloi->lowerbw_linkid = (link_bw0 < link_bw1) ? link_id0 : link_id1;
		smloi->bw_ratio = (link_bw0 < link_bw1) ?
			(1 << (link_bw1 - link_bw0)) :  (1 << (link_bw0 - link_bw1));
		p_type->asymmetric_bw = TRUE;
		p_type->lowerbw_linkid = smloi->lowerbw_linkid;
		p_type->bw_ratio = MAX(smloi->bw_ratio, p_type->bw_ratio);
	}
	if (p_type->num_emlsr++ == 0) {
		p_type->eml_bitmap = eml_bitmap;
		if (CHSPEC_IS2G(wlc_mlo_linkid_to_chspec(wlc, cfg, link_id0)) ||
			CHSPEC_IS2G(wlc_mlo_linkid_to_chspec(wlc, cfg, link_id1))) {
			p_type->has_2g = TRUE;
		} else {
			p_type->has_2g = FALSE;
		}
	} else {
		ASSERT(p_type->eml_bitmap == eml_bitmap);
	}
	p_type->highest_link_bw[link_id0] =
		MAX(p_type->highest_link_bw[link_id0], smloi->dyn_linkbw[0]);
	p_type->highest_link_bw[link_id1] =
		MAX(p_type->highest_link_bw[link_id1], smloi->dyn_linkbw[1]);

	sms_msg.max_link_bw = max_link_bw;
	sms_msg.dyn_linkbw[0] = smloi->dyn_linkbw[0];
	sms_msg.dyn_linkbw[1] = smloi->dyn_linkbw[1];
	eacopy(&scb->mld_addr, &sms_msg.mld_addr);

	if (link_id0 != WLC_LINKID(wlc)) {
		wlc_mlc_cmd_send_to_bmloi(bmloi, link_id0, MLC_DYNLINK_ADMIT,
			&sms_msg, sizeof(sms_msg), WLC_LINKID(wlc));

	}
	if (link_id1 != WLC_LINKID(wlc)) {
		wlc_mlc_cmd_send_to_bmloi(bmloi, link_id1, MLC_DYNLINK_ADMIT,
			&sms_msg, sizeof(sms_msg), WLC_LINKID(wlc));
	}
	if ((smloi->max_link_bw != max_link_bw) &&
		((link_id0 == WLC_LINKID(wlc)) || (link_id1 == WLC_LINKID(wlc)))) {
		ret = TRUE;
	}
	wlc->mloi->dynlink_param.local.upd_dirty = TRUE;

	MLO_DYNLINK_DBG(("[%s] eml_bitmap 0x%x, type %d, link_bw0 %d link_bw1 %d\n",
		__FUNCTION__, eml_bitmap, smloi->emlsr_type, link_bw0, link_bw1));

	return ret;
} /* wlc_mlo_dynlink_add_emlsr */

void
wlc_mlo_dynlink_del_emlsr(wlc_info_t *wlc, scb_mlo_unique_info_t *smloi, bool upd)
{
	uint8 tid;
	mlo_dynlink_param_type_t *p_type;

	if (!WLC_IS_MLC_MAIN(wlc)) {
		return;
	}

	ASSERT(smloi->emlsr_type != EMLSR_TYPE_INVALID);
	p_type = &wlc->mloi->dynlink_param.global.per_type_param[smloi->emlsr_type];
	ASSERT(p_type->num_emlsr > 0);
	if (--p_type->num_emlsr == 0) {
		p_type->eml_bitmap = 0;
	}
	ASSERT(wlc->mloi->dynlink_param.global.tot_num_emlsr > 0);
	wlc->mloi->dynlink_param.global.tot_num_emlsr--;
	wlc->mloi->dynlink_param.local.upd_dirty = TRUE;

	// before leaving, decrement num_fat_emlsr if counted.
	if (smloi->fat_tid_bmp) {
		smloi->fat_tid_bmp = 0;
		for (tid = 0; tid < MAX_DYNLINK_PRIO; tid++) {
			smloi->txtime_ma[tid] = 0;
		}
		wlc_mlo_dynlink_decr_fat_emlsr(wlc, p_type, smloi);

		if (upd) {
			// try instantaneous update.
			wlc_mlo_dynlink_main(wlc, FALSE);
		}
	}
} /* wlc_mlo_dynlink_del_emlsr */

static void
wlc_mlo_dynlink_incr_fat_emlsr(wlc_info_t *wlc, mlo_dynlink_param_type_t *p_type,
	scb_mlo_unique_info_t *smloi)
{
	uint8 max_link_bw;
	mlo_dynlink_param_local_t *p_local;

	max_link_bw = smloi->max_link_bw;
	if (max_link_bw == MLO_DLS_LINKBW_INVALID) {
		return;
	}

	wlc_mlo_dynlink_update_stats(wlc, DLS_UPDSTAT_DL);

	p_local = &wlc->mloi->dynlink_param.local;
	p_type->num_fat_emlsr++;
	p_type->num_fat_emlsr_maxbw[max_link_bw]++;
	p_local->tot_num_fat_emlsr++;
	setbit(&p_type->bmp_fat_emlsr_maxbw, max_link_bw);
	p_local->upd_dirty = TRUE;

	MLO_DYNLINK_DBG(("[%s] incr: type %d max_bw %d, "
		"%d[%d %d %d %d %d], asym_bw %d lowbw_lid %d bw_bmp 0x%x\n",
		__FUNCTION__, smloi->emlsr_type, max_link_bw,
		p_type->num_fat_emlsr, p_type->num_fat_emlsr_maxbw[0],
		p_type->num_fat_emlsr_maxbw[1], p_type->num_fat_emlsr_maxbw[2],
		p_type->num_fat_emlsr_maxbw[3], p_type->num_fat_emlsr_maxbw[4],
		p_type->asymmetric_bw, p_type->lowerbw_linkid,
		p_type->bmp_fat_emlsr_maxbw));

} /* wlc_mlo_dynlink_incr_fat_emlsr */

static void
wlc_mlo_dynlink_decr_fat_emlsr(wlc_info_t *wlc, mlo_dynlink_param_type_t *p_type,
	scb_mlo_unique_info_t *smloi)
{
	uint8 max_link_bw;
	mlo_dynlink_param_local_t *p_local;

	max_link_bw = smloi->max_link_bw;
	if (max_link_bw == MLO_DLS_LINKBW_INVALID) {
		WL_ERROR(("[%s] max_link_bw invalid\n", __FUNCTION__));
		return;
	}

	MLO_DYNLINK_DBG(("[%s] num_fat_emlsr decr %d %d %d[%d %d %d %d %d] "
		"%d 0x%x\n",
		__FUNCTION__, smloi->emlsr_type,
		max_link_bw, p_type->num_fat_emlsr, p_type->num_fat_emlsr_maxbw[0],
		p_type->num_fat_emlsr_maxbw[1], p_type->num_fat_emlsr_maxbw[2],
		p_type->num_fat_emlsr_maxbw[3], p_type->num_fat_emlsr_maxbw[4],
		p_type->asymmetric_bw, p_type->bmp_fat_emlsr_maxbw));

	wlc_mlo_dynlink_update_stats(wlc, DLS_UPDSTAT_DL);

	p_local = &wlc->mloi->dynlink_param.local;
	ASSERT(p_type->num_fat_emlsr > 0);
	p_type->num_fat_emlsr--;

	ASSERT(p_type->num_fat_emlsr_maxbw[max_link_bw] > 0);
	if (--p_type->num_fat_emlsr_maxbw[max_link_bw] == 0) {
		clrbit(&p_type->bmp_fat_emlsr_maxbw, max_link_bw);
	}

	ASSERT(p_local->tot_num_fat_emlsr > 0);
	p_local->tot_num_fat_emlsr--;
	p_local->upd_dirty = TRUE;

} /* wlc_mlo_dynlink_decr_fat_emlsr */

static void
wlc_mlo_dynlink_update_stats(wlc_info_t *wlc, uint8 upd_type)
{
	uint8 emlsr_type, num_emlsr, num_ulemlsr;
	mlo_dynlink_param_type_t *p_type;
	mlo_dynlink_param_local_t *p_local;
	uint32 cur_time, time_diff;

	p_local = &wlc->mloi->dynlink_param.local;
	cur_time = (uint32)OSL_SYSUPTIME_US();

	time_diff = cur_time - p_local->stats_ts;
	time_diff /= 10000;	// 10ms granurarity
	p_local->stats_ts = cur_time;

	if (upd_type & DLS_UPDSTAT_DL) {
		for (emlsr_type = 0; emlsr_type < EMLSR_TYPE_NUM; emlsr_type++) {
			p_type = &wlc->mloi->dynlink_param.global.per_type_param[emlsr_type];
			if (p_type->num_emlsr > 0) {
				num_emlsr = MIN(p_type->num_fat_emlsr, (NUM_DLS_STATS - 1));
				p_local->stats[emlsr_type][num_emlsr] += (uint16)time_diff;
			}
		}
	}
	if (upd_type & DLS_UPDSTAT_UL) {
		for (emlsr_type = 0; emlsr_type < EMLSR_TYPE_NUM; emlsr_type++) {
			p_type = &wlc->mloi->dynlink_param.global.per_type_param[emlsr_type];
			if (p_type->num_ulemlsr > 0) {
				num_ulemlsr = MIN(p_type->num_ulemlsr, (NUM_DLS_STATS - 1));
				p_local->stats_ul[emlsr_type][num_ulemlsr] += (uint16)time_diff;
			}
		}
	}
} /* wlc_mlo_dynlink_update_stats */

void
wlc_mlo_dyn_print_stats(wlc_info_t *wlc, struct bcmstrbuf *b)
{
	int i, j, num_valid = 0;
	mlo_dynlink_param_local_t *p_local;

	p_local = &wlc->mloi->dynlink_param.local;
	if (WLC_IS_MLC_MAIN(wlc)) {
		for (i = 0; i < EMLSR_TYPE_NUM; i++) {
			for (j = 0; j < NUM_DLS_STATS; j++) {
				if (p_local->stats[i][j] != 0) {
					break;
				}
			}
			if (j == NUM_DLS_STATS) {
				continue;
			}

			num_valid++;
			if (num_valid == 1) {
				bcm_bprintf(b, "\n%s", "num_fat_emlsr :");
			} else if (num_valid >= 2) {
				bcm_bprintf(b, "\n%s", "               ");
			}
			switch (i) {
			case EMLSR_TYPE0:
				bcm_bprintf(b, " [link 1+2]");
				break;
			case EMLSR_TYPE1:
				bcm_bprintf(b, " [link 0+2]");
				break;
			case EMLSR_TYPE2:
				bcm_bprintf(b, " [link 0+1]");
				break;
			default:
				ASSERT(0);
				break;
			}
			for (j = 0; j < NUM_DLS_STATS; j++) {
				bcm_bprintf(b, " %d.%02d", (p_local->stats[i][j] / 100),
					(p_local->stats[i][j] % 100));
			}
		}

		bcm_bprintf(b, "\nsmaxn_gen: %d smaxn_gen_txtech: %d, type0 %d",
			p_local->smaxn_gen_cnt, p_local->smaxn_gen_txtech_cnt,
			p_local->type_invalid_cnt);

		num_valid = 0;
		for (i = 0; i < EMLSR_TYPE_NUM; i++) {
			for (j = 0; j < NUM_DLS_STATS; j++) {
				if (p_local->stats_ul[i][j] != 0) {
					break;
				}
			}
			if (j == NUM_DLS_STATS) {
				continue;
			}

			num_valid++;
			if (num_valid == 1) {
				bcm_bprintf(b, "\n%s", "smaxn_ul:");
			} else if (num_valid >= 2) {
				bcm_bprintf(b, "\n%s", "               ");
			}
			switch (i) {
			case EMLSR_TYPE0:
				bcm_bprintf(b, " [link 1+2]");
				break;
			case EMLSR_TYPE1:
				bcm_bprintf(b, " [link 0+2]");
				break;
			case EMLSR_TYPE2:
				bcm_bprintf(b, " [link 0+1]");
				break;
			default:
				ASSERT(0);
				break;
			}
			for (j = 0; j < NUM_DLS_STATS; j++) {
				bcm_bprintf(b, " %d.%02d", (p_local->stats_ul[i][j] / 100),
					(p_local->stats_ul[i][j] % 100));
			}
		}
	}

} /* wlc_mlo_dyn_print_stats */

void
wlc_mlo_dyn_clear_stats(wlc_info_t *wlc)
{
	mlo_dynlink_param_local_t *p_local;

	p_local = &wlc->mloi->dynlink_param.local;
	bzero(p_local->stats, sizeof(p_local->stats));
	bzero(p_local->stats_ul, sizeof(p_local->stats_ul));
	p_local->smaxn_gen_cnt = 0;
	p_local->smaxn_gen_txtech_cnt = 0;
	p_local->type_invalid_cnt = 0;
} /* wlc_mlo_dyn_clear_stats */

/* block downlink transmissions of 2g link under the following conditions,
 * 1) disabling this feature is not set (wl mlo_dyn_block2g [0/1], by default 1)
 * 2) the user is in STR mode.
 * 3) tid is BE or BK.
 * 4) manual configuration for tid2link map is not set (in either global or user specific one).
 * 5) not in tri-link mode.
 * 6) two links are active including 2G link and the bw ratio of the two links is >= 8.
 * 7) hpp (high priority packet) is not set.
 * output:
 * - linkid_bitmap : set bit corresponding to 2g link
 * - tid_bitmap : set bit corresponding to tid BE and/or BK when activated (not blocked)
 */
void
wlc_mlo_dyn_block_str2g(wlc_info_t *wlc, scb_t *scb, uint8 *linkid_bitmap, uint8 *tid_bitmap)
{
	uint8 link_iter, link_map;
	bss_mlo_unique_info_t *bmloi;
	scb_mlo_unique_info_t *smloi;
	bool is_2g_bw20 = FALSE;
	uint8 bw0 = 0, linkid0 = 0;

	if (!wlc->mloi->dynlink_param.block_2g_str) {
		return;
	}

	smloi = SCB_MLO_CUBBY(wlc->mloi, scb);
	bmloi = BSS_MLO_CUBBY(wlc->mloi, scb->bsscfg);

	if (MLO_IS_FORCE_T2L(bmloi) || MLO_IS_SMLOI_FORCE_T2L(smloi)) {
		return;
	}

	if (smloi->mlo_info.client_mode != MLO_STR) {
		return;
	}

	if (smloi->mlo_info.assoc_info.num_link >= 3) {
		// tri-link mode
		return;
	}

	link_map = smloi->mlo_info.active_link_map;
	FOREACH_BIT_IN_BMP(link_map, link_iter) {
		link_rate_amsdu_info_t *rate_amsdu_info = &smloi->rate_amsdu_info[link_iter];
		if (CHSPEC_IS2G(wlc_mlo_linkid_to_chspec(wlc, scb->bsscfg, link_iter))) {
			*linkid_bitmap = NBITVAL(link_iter);
			is_2g_bw20 =
				(rate_amsdu_info->link_bw == BW_20MHZ) ? TRUE : FALSE;
		} else {
			if (rate_amsdu_info->link_bw > bw0) {
				bw0 = rate_amsdu_info->link_bw;
				linkid0 = link_iter;
			}
		}
	}

	/* when only one link is active,
	 * if 2g is active, then linkid_bitmap has 2g link bit set and tid_bitmap = 3.
	 * if 2g is inactive, then linkid_bitmap = 0, i.e., don't do anything.
	 */

	if (*linkid_bitmap && (bw0 != 0)) {
		// both 2g and the other link are active,
		if (is_2g_bw20) {
			if ((bw0 < BW_160MHZ) || ((bw0 == BW_160MHZ) &&
				(wlc->mloi->disabled_subchans_bmp[linkid0] != 0))) {
				return;
			}
		} else {
			if ((bw0 < BW_320MHZ) || ((bw0 == BW_320MHZ) &&
				(wlc->mloi->disabled_subchans_bmp[linkid0] != 0))) {
				return;
			}
		}
		*tid_bitmap = 0;
#ifdef WL_LSAD
		*tid_bitmap |= (wlc_lsa_get_dl_hpp_tid_bitmap(wlc, scb) &
			MLO_LISA_TID_BMP);
#endif
	}
} /* wlc_mlo_dyn_block_str2g */

void
wlc_mlo_dynlink_in_wdog(wlc_info_t *wlc)
{
	if (WLC_IS_MLC_MAIN(wlc) && wlc->mloi->dynlink_param.enabled) {
		wlc_mlo_dynlink_update_stats(wlc, DLS_UPDSTAT_BOTH);
	} else {
		wlc_mlo_dynlink_update_stats(wlc, DLS_UPDSTAT_UL);
	}

	// count the number of ULMU users and set smaxn_ul.
	// smaxn_ul is applied all the time, as there is no use case where it is not needed.
	if (!WLC_IS_MLC_MAIN(wlc) || !wlc->mloi->dynlink_param.enabled) {
		return;
	}
	wlc_mlo_dynlink_main_ul(wlc);

	wlc_mlo_dynlink_decay_hofdelay(wlc);
} /* wlc_mlo_dynlink_in_wdog */
