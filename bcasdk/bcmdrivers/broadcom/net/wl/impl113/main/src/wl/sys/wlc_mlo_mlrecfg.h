/*
 * 802.11be Multi-Link Reconfig operation.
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
 * $Id: wlc_mlo_mlrecfg.h 879565 2026-09-24 21:54:48Z $
 */

#ifndef _wlc_mlo_mlrecfg_h_
#define _wlc_mlo_mlrecfg_h_

#ifdef WL_MLO

extern int wlc_mlo_reconfigure_link(wlc_mlo_info_t *mloi,
		wlc_bsscfg_t *bsscfg, wlc_add_del_link_t *add_del_link);
extern int wlc_mlo_sta_reconfigure_link_req(wlc_mlo_info_t *mloi,
		wlc_bsscfg_t *bsscfg, wlc_add_del_link_t *add_del_link);
extern int wlc_mlo_sta_reconfigure_link_resp(wlc_mlo_info_t *mloi,
		wlc_bsscfg_t *bsscfg, wlc_add_del_link_t *add_del_link);
extern bool wlc_mlo_bss_is_reconfigured(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg);
extern int wlc_mlo_check_reconfiguration(wlc_info_t *wlc);
extern void wlc_mlo_role_reconfig(wlc_info_t *wlc, uint8 new_mlo_unit);
extern int wlc_mlo_write_reconfig_ml_ie(bss_mlo_unique_info_t *bmloi,
		wlc_bsscfg_t *cfg, uint8 *buf, uint16 buf_len);
extern int wlc_mlo_calc_reconfig_ml_ie(bss_mlo_unique_info_t *bmloi, wlc_bsscfg_t *cfg);
extern int wlc_mlo_parse_reconfig_ml_ie(void *ctx, wlc_iem_parse_data_t *data);
extern int wlc_mlo_recfg_mlie_parse_psta_prf_se(void *ctx, wlc_iem_parse_data_t *data);
extern int wlc_mlo_add_del_link(void *ctx, uint8 *params, uint16 plen, uint8 *result,
		uint16 *rlen, bool set, wlc_if_t *wlcif);
extern int wlc_mlo_add_del_nlinks(void *ctx, uint8 *params, uint16 plen, uint8 *result,
		uint16 *rlen, bool set, wlc_if_t *wlcif);
extern int
wlc_mlo_btm_req_add_del_nlinks(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg);
extern void
wlc_mlo_mlrecfg_btm_req_update(wlc_info_t *wlc, wlc_bsscfg_t *cfg, scb_t *scb,
	uint8 *sub_ml_ie, uint8 sub_ml_ie_len);
extern int
wlc_mlo_process_add_del_link_req(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint8 *param,
	int param_len, uint32 sender_linkid, uint32 info_link_id);
extern int
wlc_mlo_process_add_del_link_resp(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint8 *param,
	int param_len, uint32 sender_linkid, uint32 info_link_id);
extern bool
wlc_mlo_parse_numlinks_reconfig_ml_ie(wlc_bsscfg_t *bsscfg, wlc_mlo_info_t *mloi,
	uint8 *ie, scb_t *scb);
extern uint32 wlc_mlo_add_group_key_data(wlc_bsscfg_t *cfg, scb_t *scb,
		uint8 *buf, uint32 buf_len);
extern int wlc_mlo_install_group_key(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg,
		const uint8 *buf, size_t len);
extern int
wlc_mlo_install_pairwise_key(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, scb_t *scb,
		uint add_link, struct ether_addr *link_addr);

extern int
wlc_mlo_send_add_del_link_req(wlc_info_t *wlc, wlc_bss_info_t *cfg, scb_t *scb,
	void *add_del_link);

bool wlc_mlo_is_scb_reconfig_add_active(wlc_info_t *wlc, struct scb *scb);
static inline uint32 WPA_GET_BE32(const uint8 *a)
{
	return ((uint32) a[0] << 24) | (a[1] << 16) | (a[2] << 8) | a[3];
}

static inline uint16 WPA_GET_LE16(const uint8 *a)
{
	return (a[1] << 8) | a[0];
}

#define ASSOC_RESP_CAP_SIZE  2
#define RECONFIG_ASSOC_RESP_BUF 1024
#define RECONFIG_RESP_MODIFY_BUF  512

#define RSN_SELECTOR_GET(a) WPA_GET_BE32((const uint8 *) (a))
#define RSN_SELECTOR(a, b, c, d) \
	((((uint32) (a)) << 24) | (((uint32) (b)) << 16) | (((uint32) (c)) << 8) | \
	(uint32) (d))
#define RSN_KEY_DATA_MLO_GTK RSN_SELECTOR(0x00, 0x0f, 0xac, 16)
#define RSN_KEY_DATA_MLO_IGTK RSN_SELECTOR(0x00, 0x0f, 0xac, 17)
#define RSN_KEY_DATA_MLO_BIGTK RSN_SELECTOR(0x00, 0x0f, 0xac, 18)
#define RSN_SELECTOR_LEN 4
#define GRP_KEY_LEN_BYTE 1
struct wpa_mlo_mgmt_kde {
	uint8 keyid[2];
	uint8 ipn[6];
	uint8 link;
	uint8 mlo_mgmt_gtk[32];
};
#endif /* WL_MLO */
#endif /* _wlc_mlo_mlrecfg_h_ */
