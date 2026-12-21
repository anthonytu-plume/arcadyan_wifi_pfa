/*
 * 802.11be Multi-Link TID TO LINK Mapping operation.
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
 * $Id: wlc_mlo_ttlm.h 879349 2026-09-21 08:19:32Z $
 */

#ifndef _wlc_mlo_ttlm_h_
#define _wlc_mlo_ttlm_h_

#ifdef WL_MLO

/* Set TID-to-Link mapping negotiation supported by local MLD */
extern int wlc_mlo_cmd_set_tid_map(wlc_mlo_info_t *mloi, wl_mlo_t2l_map_iov_t *tid_map,
	wlc_bsscfg_t *cfg);
extern uint8 _wlc_mlo_get_tid_map(wlc_info_t *wlc, scb_t *scb, uint8 link_id, uint8 dir);
/* set tidmap to the link */
extern int wlc_mlo_tid2link_set_tidmap(wlc_mlo_info_t *mloi, wlc_bsscfg_t *bsscfg, uint8 link_id,
	uint8 tidmap, uint8 direction, uint8 map_mode);
extern uint wlc_mlo_calc_tid_map_ie_len(void *ctx, wlc_iem_calc_data_t *data);
extern uint8 wlc_mlo_tid2link_mapping_neg_get(wlc_mlo_info_t *mloi, wlc_bsscfg_t *bsscfg);

extern void wlc_mlo_tid_map_config(wlc_mlo_info_t *mloi, scb_t *scb);
extern int wlc_mlo_write_tid_map_ie(void *ctx, wlc_iem_build_data_t *data);
#ifdef WL11BN
/* Raw TID-To-Link Mapping element builder for callers outside the
 * wlc_iem_build_data_t framework (e.g. UHR SBT's ST Update Notification).
 */
extern int wlc_mlo_write_tid_map_ie_for_link_state(wlc_mlo_info_t *mloi, wlc_bsscfg_t *cfg,
	uint8 *buf, uint16 buflen, uint16 *ielen);
#endif /* WL11BN */
extern void
wlc_mlo_tid_map_set(wlc_mlo_info_t *mloi, scb_t *scb, uint8 map, uint8 dir, uint8 link_id);
extern void
wlc_mlo_set_default_tid_map_assoc(wlc_info_t *wlc, wlc_bsscfg_t *cfg, scb_t *scb);
extern int wlc_mlo_parse_tid_map_ie(void *ctx, wlc_iem_parse_data_t *data);
extern int
wlc_mlo_cmd_tid_map(void *ctx, uint8 *params, uint16 plen,
	uint8 *result, uint16 *rlen, bool set, wlc_if_t *wlcif);
extern int wlc_mlo_cmd_tid_map_enab(void *ctx, uint8 *params, uint16 plen, uint8 *result,
	uint16 *rlen, bool set, wlc_if_t *wlcif);

/* process TID-to-Link Mapping request */
extern void wlc_mlo_proc_tid_map_req(wlc_mlo_info_t *mloi, scb_t *scb,
		struct dot11_management_header *hdr, uint8 *body,
		uint body_len);
/* from wlc_mlo.h */
extern uint8	wlc_mlo_get_tid_map(wlc_info_t *wlc, scb_t *scb, uint8 dir);
/* process TID-to-Link Mapping response */
extern void	wlc_mlo_proc_tid_map_resp(wlc_mlo_info_t *mloi, scb_t *scb,
		struct dot11_management_header *hdr, uint8 *body, uint body_len);
/* process TID-to-Link Mapping teardown */
extern void	wlc_mlo_proc_tid_map_teardown(wlc_mlo_info_t *mloi, scb_t *scb,
		struct dot11_management_header *hdr, uint8 *body, uint body_len);
extern void wlc_mlo_tid_map_config(wlc_mlo_info_t *mloi, scb_t *scb);
extern void wlc_mlo_tid2link_pretbtt_callback(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
extern int wlc_mlo_adv_ttlm_tune(void *ctx, uint8 *params, uint16 plen, uint8 *result,
	uint16 *rlen, bool set, wlc_if_t *wlcif);

/* Default TID bitmap (TIDs allowed to transmit on the link - all TIDs 0 - 7) */
#define WLC_MLO_TID_MAP_DIR_BIT_POS(dir)		NBITVAL(dir)
/* To indicate operation should be applyed on all links */
#define TID_MAP(t)			(1u << (t))
#define FOREACH_TID(t)			for (t = 0u; t <= 7u; t ++)
#define FOREACH_DIR(d) \
	for (d = EHT_TID_MAP_DIR_UPLINK; d < EHT_TID_MAP_DIR_BOTH; d++)
#define WLC_MLO_LINKID_ALL		0xFFu

#endif /* WL_MLO */
#endif /* _wlc_mlo_ttlm_h_ */
