/*
 * bas_wlhal_sta_info gets sta info fdt format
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
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 */
#include <linux/libfdt_env.h>
#include <linux/libfdt.h>
#include <typedefs.h>
#include <bcmendian.h>
#include <bcmdefs.h>
#include <bcmutils.h>
#include <bcmstdlib_s.h>
#include <bcmwifi_rspec.h>
#include <bas_wlhal_common.h>
#include <bas_wlhal_dbg.h>
int
bas_wlhal_get_sta_info(void *hal_response, int offset_response, void *buf)
{
	sta_info_all_t *sta_info_all = (sta_info_all_t *)buf;
	uint32 sta_info_len = 0;
	uint16 data_offset, len;
	sta_info_t *sta = NULL;
	uint8 *sta_data = NULL;
	int i;
	char buf_chanspec[20];
	uint32 rxdur_total = 0;
	bool have_rxdurtotal = FALSE;
	chanspec_t chanspec = { 0 };
	bool have_chanspec = FALSE;
	bas_wlhal_rateset_args_u_t *rateset_adv = NULL;
	uint32 wpauth = 0;
	uint8 algo = 0;
	int8 srssi = 0;
	uint8 rrm_cap[DOT11_RRM_CAP_LEN];
	uint8 *rs_ht_mcs = NULL;
	uint16 *rs_vht_mcs = NULL;
	uint16 *rs_he_mcs = NULL;
	uint16(*rs_eht_mcs)[WL_RXTX_SZ][WL_EHT_BW_SZ][EHT_MCS_MAP_NSS_MAX] = NULL;
	int mcs = -1, nss = 0;
	int bw_rspec = 0;
	const char *_bw[] = { "20", "40", "80", "160", "320" };
	int sgi = 0;
	uint max_rate = 0;
	bool dcm, mcs_valid = FALSE;
	char line[512];
	char line1[16];
	int offset_mlo, offset_tx_nrate, offset_rx_nrate, offset_sta;

	sta_info_all = (sta_info_all_t *)buf;
	sta_info_all->count = ltoh16(sta_info_all->count);
	sta_info_all->length = ltoh16(sta_info_all->length);
	data_offset = ltoh16(sta_info_all->data_offset);
	sta_data = ((uint8 *)sta_info_all + data_offset);
	sta_info_len = sizeof(sta_info_v8_t);
	len = sizeof(*sta_info_all) + (sta_info_all->count * sta_info_len);
	for (i = 0; i < sta_info_all->count; i++) {
		snprintf(line1, sizeof(line1), "sta%d", i);
		offset_sta = fdt_add_subnode(hal_response, offset_response, line1);
		sta = (sta_info_t *)(sta_data);
		fdt_setprop_u32(hal_response, offset_sta, "sta_info_ver", ltoh16(sta->ver));
		fdt_setprop_u32(hal_response, offset_sta, "rx_dur_total", ltoh32(sta->rx_dur_total));
		have_rxdurtotal = TRUE;
		fdt_setprop_u32(hal_response, offset_sta, "chanspec", ltoh16(sta->chanspec));
		chanspec = ltoh16(sta->chanspec);
		wf_chspec_ntoa(chanspec, buf_chanspec);
		fdt_setprop_string(hal_response, offset_sta, "chanspec_str", buf_chanspec);
		have_chanspec = TRUE;
		wpauth = ltoh32(sta->wpauth);
		fdt_setprop_u32(hal_response, offset_sta, "wpaauth", ltoh32(sta->wpauth));
		fdt_setprop_u32(hal_response, offset_sta, "srssi", ltoh32(sta->srssi));
		fdt_setprop_u32(hal_response, offset_sta, "he_flags", ltoh32(sta->he_flags));
		fdt_setprop_u32(hal_response, offset_sta, "omi", ltoh16(sta->omi));
		memcpy_s(rrm_cap, DOT11_RRM_CAP_LEN, sta->rrm_capabilities, DOT11_RRM_CAP_LEN);
#if WL_EHT_IOCTL_VER >= 2
		if (sta->flags & WL_STA_EHT_CAP) {
			fdt_setprop_u32(hal_response, offset_sta, "eht_flags", ltoh32(sta->eht_flags));
		}
#endif /* WL_EHT_IOCTL_VER */
		if (sta->flags & WL_STA_MLO_CAP) {
			fdt_setprop_u32(hal_response, offset_sta, "tid_map_dir_bmp", ltoh16(sta->tid_map_dir_bmp));
			fdt_setprop_u32(hal_response, offset_sta, "eml_cap", ltoh16(sta->eml_cap));
		}

		algo = sta->algo;
		rateset_adv = (bas_wlhal_rateset_args_u_t *)&sta->rateset_adv;
		fdt_setprop_u32(hal_response, offset_sta, "cap", ltoh16(sta->cap));
		fdt_setprop_u32(hal_response, offset_sta, "aid", WL_STA_AID((ltoh16(sta->aid))));
		fdt_setprop_u32(hal_response, offset_sta, "flags", ltoh32(sta->flags));
		fdt_setprop_u32(hal_response, offset_sta, "idle_time_secs", ltoh32(sta->idle));
		sta->rateset.count = ltoh32(sta->rateset.count);
		fdt_setprop_u32(hal_response, offset_sta, "in_network_time_secs", ltoh32(sta->in));
		fdt_setprop_u32(hal_response, offset_sta, "listen_interval_inms", ltoh32(sta->listen_interval_inms));
		fdt_setprop_u32(hal_response, offset_sta, "ht_capabilities", ltoh16(sta->ht_capabilities));
		fdt_setprop_u32(hal_response, offset_sta, "vht_flags", ltoh16(sta->vht_flags));
		fdt_setprop_string(hal_response, offset_sta, "mac_address", bas_wlhal_ether_etoa(&sta->ea));
		bas_wlhal_get_rateset(hal_response, offset_sta, sta->rateset.rates, sta->rateset.count);
		bzero(line, sizeof(line));
		snprintf(line, sizeof(line), "%s%s%s",
		    (sta->flags & WL_STA_AUTHE) ? "AUTHENTICATED " : "",
		    (sta->flags & WL_STA_ASSOC) ? "ASSOCIATED " : "",
		    (sta->flags & WL_STA_AUTHO) ? "AUTHORIZED " : "");
		fdt_setprop_string(hal_response, offset_sta, "state", line);
		fdt_setprop_string(hal_response, offset_sta, "connection", (wpauth > 0x01) ? "SECURED" : "OPEN");
		if (wpauth == 0x00) {
			fdt_setprop_string(hal_response, offset_sta, "auth", "AUTH-DISABLED");    /* Legacy (i.e., non-WPA) */
		} else if (wpauth == 0x1) {
			fdt_setprop_string(hal_response, offset_sta, "auth", "AUTH-NONE");        /* none (IBSS) */
		} else if (wpauth == 0x2) {
			fdt_setprop_string(hal_response, offset_sta, "auth", "AUTH-UNSPECIFIED"); /* over 802.1x */
		} else if (wpauth == 0x4) {
			fdt_setprop_string(hal_response, offset_sta, "auth", "WPA-PSK");      /* Pre-shared key */
		} else if (wpauth == 0x40) {
			fdt_setprop_string(hal_response, offset_sta, "auth", "WPA-PSK");      /* over 802.1x */
		} else if (wpauth == 0x80) {
			fdt_setprop_string(hal_response, offset_sta, "auth", "WPA2-PSK");     /* Pre-shared key */
		} else if (wpauth == 0x84) {
			fdt_setprop_string(hal_response, offset_sta, "auth", "WPA-PSK + WPA2-PSK");   /* Pre-shared key */
		} else if (wpauth == 0x100) {
			fdt_setprop_string(hal_response, offset_sta, "auth", "BRCM_AUTH_PSK");    /* BRCM specific PSK */
		} else if (wpauth == 0x200) {
			fdt_setprop_string(hal_response, offset_sta, "auth", "BRCM_AUTH_DPT");  /* DPT PSK without group keys */
		} else if (wpauth == 0x1000) {
			fdt_setprop_string(hal_response, offset_sta, "auth", "WPA2_AUTH_MFP");    /* MFP (11w) */
		} else if (wpauth == 0x4000) {
			fdt_setprop_string(hal_response, offset_sta, "auth", "WPA2_AUTH_FT");     /* Fast Transition */
		} else if (wpauth == 0x4080) {
			fdt_setprop_string(hal_response, offset_sta, "auth", "WPA2-PSK+FT");      /* Fast Transition */
		} else if (wpauth == 0x4084) {
			fdt_setprop_string(hal_response, offset_sta, "auth", "WPA-PSK + WPA2-PSK + FT");  /* Fast Transition */
		} else if (wpauth == 0x40000) {
			fdt_setprop_string(hal_response, offset_sta, "auth", "WPA3-SAE");     /* WPA3-SAE */
		} else if (wpauth == 0x40080) {
			fdt_setprop_string(hal_response, offset_sta, "auth", "WPA2-PSK WPA3-SAE");    /* WPA2-PSK + WPA3-SAE */
		} else {
			fdt_setprop_string(hal_response, offset_sta, "auth", "UNKNOWN AUTH");     /* Unidentified */
		}
		fdt_setprop_string(hal_response, offset_sta, "crypto", bcm_crypto_algo_name(algo));
		bzero(line, sizeof(line));
		snprintf(line, sizeof(line), "%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s",
		    (sta->flags & WL_STA_BRCM) ? "BRCM " : "",
		    (sta->flags & WL_STA_WME) ? "WME " : "",
		    (sta->flags & WL_STA_PS) ? "PS " : "",
		    (sta->flags & WL_STA_NONERP) ? "No-ERP " : "",
		    (sta->flags & WL_STA_APSD_BE) ? "APSD_BE " : "",
		    (sta->flags & WL_STA_APSD_BK) ? "APSD_BK " : "",
		    (sta->flags & WL_STA_APSD_VI) ? "APSD_VI " : "",
		    (sta->flags & WL_STA_APSD_VO) ? "APSD_VO " : "",
		    (sta->flags & WL_STA_N_CAP) ? " N_CAP " : "",
		    (sta->flags & WL_STA_VHT_CAP) ? "VHT_CAP " : "",
		    (sta->flags & WL_STA_HE_CAP) ? "HE_CAP " : "",
		    (sta->flags & WL_STA_AMPDU_CAP) ? "AMPDU " : "",
		    (sta->flags & WL_STA_AMSDU_CAP) ? "AMSDU " : "",
		    (sta->flags & WL_STA_MIMO_PS) ? "MIMO-PS " : "",
		    (sta->flags & WL_STA_MIMO_RTS) ? "MIMO-PS-RTS " : "",
		    (sta->flags & WL_STA_WPS) ? "WPS " : "",
		    (sta->flags & WL_STA_GBL_RCLASS) ? "GBL_RCLASS " : "",
		    (sta->flags & WL_STA_MBO_CAP) ? "MBO_CAP " : "",
		    (sta->flags & WL_STA_DWDS_CAP) ? "DWDS_CAP " : "",
		    (sta->flags & WL_STA_DWDS) ? "DWDS_ACTIVE " : "",
		    (sta->flags & WL_STA_MAP) ? "MAP " : "",
		    (sta->flags & WL_STA_WDS) ? "WDS " : "",
		    (sta->flags & WL_STA_WDS_LINKUP) ? "WDS_LINKUP " : "",
		    (sta->flags & WL_SPP_AMSDU_CAP) ? "SPP_AMSDU " : "",
		    (sta->flags & WL_STA_DTPC_CAP) ? "DTPC " : "",
		    (sta->flags & WL_STA_EHT_CAP) ? "EHT_CAP " : "",
		    (sta->flags & WL_STA_MLO_CAP) ? "MLO_CAP " : "");

		fdt_setprop_u32(hal_response, offset_sta, "flags", sta->flags);
		fdt_setprop_string(hal_response, offset_sta, "flags_decoded", line);
		fdt_setprop_u32(hal_response, offset_sta, "flags2", sta->flags2);
		if (sta->len >= STRUCT_SIZE_THROUGH(sta, flags2)) {
			fdt_setprop_string(hal_response, offset_sta,
			    "flags2_decoded", (sta->flags2 & WL_STA_PSEUDO_MLO_CAP) ? "PSEUDO_MLO_CAP" : "");
		}
		bzero(line, sizeof(line));
		snprintf(line, sizeof(line), "%s%s%s%s%s%s%s%s%s",
		    (sta->ht_capabilities & WL_STA_CAP_LDPC_CODING) ? "LDPC  " : "",
		    (sta->ht_capabilities & WL_STA_CAP_40MHZ) ? "40MHz " : " ",
		    (sta->ht_capabilities & WL_STA_CAP_GF) ? "GF " : "",
		    (sta->ht_capabilities & WL_STA_CAP_SHORT_GI_20) ? "SGI20 " : "",
		    (sta->ht_capabilities & WL_STA_CAP_SHORT_GI_40) ? "SGI40 " : "",
		    (sta->ht_capabilities & WL_STA_CAP_TX_STBC) ? "STBC-Tx " : "",
		    (sta->ht_capabilities & WL_STA_CAP_RX_STBC_MASK) ? "STBC-Rx " : "",
		    (sta->ht_capabilities & WL_STA_CAP_DELAYED_BA) ? "D-BlockAck " : "",
		    (sta->ht_capabilities & WL_STA_CAP_40MHZ_INTOLERANT) ? "40-Intl " : "");

		fdt_setprop_u32(hal_response, offset_sta, "ht_capabilities", sta->ht_capabilities);
		fdt_setprop_string(hal_response, offset_sta, "ht_capabilities_decoded", line);
		bzero(line, sizeof(line));
		if (sta->flags & WL_STA_VHT_CAP) {
			snprintf(line, sizeof(line), "%s%s%s%s%s%s%s%s%s%s%s",
			    (sta->vht_flags & WL_STA_VHT_LDPCCAP) ? "LDPC " : "",
			    (sta->vht_flags & WL_STA_SGI80) ? "SGI80 " : "",
			    (sta->vht_flags & WL_STA_SGI160) ? "SGI160 " : "",
			    (sta->vht_flags & WL_STA_VHT_TX_STBCCAP) ? "STBC-Tx " : "",
			    (sta->vht_flags & WL_STA_VHT_RX_STBCCAP) ? "STBC-Rx " : "",
			    (sta->vht_flags & WL_STA_SU_BEAMFORMER) ? "SU-BFR " : "",
			    (sta->vht_flags & WL_STA_SU_BEAMFORMEE) ? "SU-BFE " : "",
			    (sta->vht_flags & WL_STA_MU_BEAMFORMER) ? "MU-BFR " : "",
			    (sta->vht_flags & WL_STA_MU_BEAMFORMEE) ? "MU-BFE " : "",
			    (sta->vht_flags & WL_STA_VHT_TXOP_PS) ? "TXOPPS " : "",
			    (sta->vht_flags & WL_STA_HTC_VHT_CAP) ? "VHT-HTC " : "");
		}
		fdt_setprop_u32(hal_response, offset_sta, "vht_capabilities", sta->vht_flags);
		fdt_setprop_string(hal_response, offset_sta, "vht_capabilities_decoded", line);
		bzero(line, sizeof(line));
		if (sta->flags & WL_STA_HE_CAP) {
			snprintf(line, sizeof(line), "%s%s%s%s%s%s%s",
			    (sta->he_flags & WL_STA_HE_LDPCCAP) ? "LDPC " : "",
			    (sta->he_flags & WL_STA_HE_TX_STBCCAP) ? "STBC-Tx " : "",
			    (sta->he_flags & WL_STA_HE_RX_STBCCAP) ? "STBC-Rx " : "",
			    (sta->he_flags & WL_STA_HE_HTC_CAP) ? "HE-HTC " : "",
			    (sta->he_flags & WL_STA_HE_SU_BEAMFORMER) ? "SU-BFR " : "",
			    (sta->he_flags & WL_STA_HE_SU_MU_BEAMFORMEE) ? "SU&MU-BFE " : "",
			    (sta->he_flags & WL_STA_HE_MU_BEAMFORMER) ? "MU-BFR " : "");
		}

		fdt_setprop_u32(hal_response, offset_sta, "he_capabilities", sta->he_flags);
		fdt_setprop_string(hal_response, offset_sta, "he_capabilities_decoded", line);

		if (sta->flags & WL_STA_HE_CAP) {
			int offset_omi;
			fdt_setprop_u32(hal_response, offset_sta, "omi", sta->omi);
			offset_omi = fdt_add_subnode(hal_response, offset_sta, "operating_mode_indication");
			fdt_setprop_u32(hal_response, offset_omi, "omi", sta->omi);
			fdt_setprop_string(hal_response, offset_omi, "bandwidth_mhz", _bw[WL_STA_OMI_CHANNEL_WIDTH(sta->omi)]);
			fdt_setprop_u32(hal_response, offset_omi, "rx_nss", 1 + WL_STA_OMI_RX_NSS(sta->omi));
			fdt_setprop_u32(hal_response, offset_omi, "tx_nss", 1 + WL_STA_OMI_TX_NSTS(sta->omi));
			fdt_setprop_u32(hal_response, offset_omi, "er_su_disable", WL_STA_OMI_ER_SU_DISABLE(sta->omi) ? 1 : 0);
			fdt_setprop_u32(hal_response, offset_omi, "ul_mu_disable", WL_STA_OMI_UL_MU_DISABLE(sta->omi) ? 1 : 0);
			fdt_setprop_u32(hal_response, offset_omi, "ul_mu_data_disable", WL_STA_OMI_UL_MU_DATA_DISABLE(sta->omi) ? 1 : 0);
			fdt_setprop_u32(hal_response, offset_omi, "dl_mu_mimo_resound", WL_STA_OMI_DL_MUMIMO_RESOUND(sta->omi) ? 1 : 0);

			bzero(line, sizeof(line));

			if (sta->twt_info != 0) {
				snprintf(line, sizeof(line), "%s%s%s",
				    (sta->twt_info & WL_STA_TWT_CAP) ? "CAPABLE " : "",
				    (sta->twt_info & WL_STA_TWT_SCHEDULED) ? "NEGOTIATED " : "",
				    (sta->twt_info & WL_STA_TWT_ACTIVE) ? "ACTIVE " : (
					(sta->twt_info & WL_STA_TWT_SCHEDULED) ? "PAUSED " : ""));
			}
			fdt_setprop_u32(hal_response, offset_omi, "twt_info", sta->twt_info);
			fdt_setprop_string(hal_response, offset_omi, "twt_info_decoded", line);
		}
#if WL_EHT_IOCTL_VER >= 2
		if (sta->flags & WL_STA_EHT_CAP) {
			bzero(line, sizeof(line));
			fdt_setprop_u32(hal_response, offset_sta, "eht_caps", sta->eht_flags);
			snprintf(line, sizeof(line), "%s%s%s",
			    (sta->eht_flags & WL_STA_EHT_SU_BEAMFORMER) ? "SU-BFR " : "",
			    (sta->eht_flags & WL_STA_EHT_MU_BEAMFORMER) ? "MU-BFR " : "",
			    (sta->eht_flags & WL_STA_EHT_SU_MU_BEAMFORMEE) ? "SU-MU-BFE " : "");
			fdt_setprop_string(hal_response, offset_sta, "eht_caps_decoded", line);
		}
#endif /* WL_EHT_IOCTL_VER */

		offset_mlo = fdt_add_subnode(hal_response, offset_sta, "mlo");
		if (sta->flags & WL_STA_MLO_CAP) {
			int offset_mlo_links, offset_mlo_link, offset_tx_nrate, offset_rx_nrate;
			char link_index[16];
			fdt_setprop_string(hal_response, offset_mlo, "peer_mld_address", bas_wlhal_ether_etoa(&sta->peer_mld));
			offset_mlo_links = fdt_add_subnode(hal_response, offset_mlo, "links");
			fdt_setprop_u32(hal_response, offset_mlo, "num_links", sta->mlo_unit);
			if (!sta->mlo_unit) {
				snprintf(link_index, sizeof(link_index), "%s%d", "link", i);
				offset_mlo_link = fdt_add_subnode(hal_response, offset_mlo_links, link_index);
				for (i = 0; i < (MAX_MLO_LINKS - 1); i++) {
					sta->rspec_map_aap[i] = ltoh32(sta->rspec_map_aap[i]);
					offset_tx_nrate = fdt_add_subnode(hal_response, offset_mlo_link, "tx_nrate");
					bas_wlhal_get_nrate(hal_response, offset_tx_nrate, sta->rspec_map_aap[i], WLC_IOCTL_VERSION);
					offset_rx_nrate = fdt_add_subnode(hal_response, offset_mlo_link, "tx_nrate");
					sta->rx_rspec_map_aap[i] = ltoh32(sta->rx_rspec_map_aap[i]);
					bas_wlhal_get_nrate(hal_response, offset_rx_nrate, sta->rx_rspec_map_aap[i], WLC_IOCTL_VERSION);
				}
			}
		}
		if (sta->flags & WL_STA_SCBSTATS) {
			fdt_setprop_u32(hal_response, offset_sta, "tx_tot_pkts", ltoh32(sta->tx_tot_pkts));
			fdt_setprop_u32(hal_response, offset_sta, "tx_tot_bytes", htol64(sta->tx_tot_bytes));
			fdt_setprop_u32(hal_response, offset_sta, "tx_ucast_pkts", ltoh32(sta->tx_pkts));
			fdt_setprop_u64(hal_response, offset_sta, "tx_ucast_bytes", htol64(sta->tx_ucast_bytes));
			fdt_setprop_u32(hal_response, offset_sta, "tx_mcast_pkts", ltoh32(sta->tx_mcast_pkts));
			fdt_setprop_u64(hal_response, offset_sta, "tx_mcast_bytes", htol64(sta->tx_mcast_bytes));
			fdt_setprop_u32(hal_response, offset_sta, "tx_failures", ltoh32(sta->tx_failures));
			fdt_setprop_u32(hal_response, offset_sta, "rx_tot_pkts", ltoh32(sta->rx_tot_pkts));
			fdt_setprop_u64(hal_response, offset_sta, "rx_tot_bytes", htol64(sta->rx_tot_bytes));
			if (have_rxdurtotal) {
				fdt_setprop_u32(hal_response, offset_sta, "rxdur_total", rxdur_total);
			}
			fdt_setprop_u32(hal_response, offset_sta, "rx_ucast_pkts", ltoh32(sta->rx_ucast_pkts));
			fdt_setprop_u64(hal_response, offset_sta, "rx_ucast_bytes", htol64(sta->rx_ucast_bytes));
			fdt_setprop_u32(hal_response, offset_sta, "rx_mcast_pkts", ltoh32(sta->rx_mcast_pkts));
			fdt_setprop_u64(hal_response, offset_sta, "rx_mcast_bytes", htol64(sta->rx_mcast_bytes));
			fdt_setprop_u32(hal_response, offset_sta, "tx_rate_kbps", ltoh32(sta->tx_rate));
			fdt_setprop_u32(hal_response, offset_sta, "tx_rate_fallback_kpbs", ltoh32(sta->tx_rate_fallback));
			fdt_setprop_u32(hal_response, offset_sta, "rx_rate_kbps", ltoh32(sta->rx_rate));
			fdt_setprop_u32(hal_response, offset_sta, "median_tx_rate_kbps", bas_wlhal_sta_info_get_median_rate(sta->tx_rate_log, WL_MAX_RATE_LOG));
			fdt_setprop_u32(hal_response, offset_sta, "median_rx_rate_kbps", bas_wlhal_sta_info_get_median_rate(sta->rx_rate_log, WL_MAX_RATE_LOG));

			fdt_setprop_u32(hal_response, offset_sta, "rx_decrypt_succeeds", ltoh32(sta->rx_decrypt_succeeds));
			fdt_setprop_u32(hal_response, offset_sta, "rx_decrypt_failures", ltoh32(sta->rx_decrypt_failures));
			fdt_setprop_u32(hal_response, offset_sta, "tx_pkts_retried", ltoh32(sta->tx_pkts_retried));

			fdt_setprop(hal_response, offset_sta, "rx_lastpkt_rssi", (void *)sta->rx_lastpkt_rssi, WL_RSSI_ANT_MAX);
			fdt_setprop(hal_response, offset_sta, "rssi", (void *)sta->rssi, WL_RSSI_ANT_MAX);
			fdt_setprop(hal_response, offset_sta, "nf", (void *)sta->nf, WL_RSSI_ANT_MAX);

			fdt_setprop_u32(hal_response, offset_sta, "tx_pkts_total", ltoh32(sta->tx_pkts_total));
			fdt_setprop_u32(hal_response, offset_sta, "tx_pkts_retries", ltoh32(sta->tx_pkts_retries));
			fdt_setprop_u32(hal_response, offset_sta, "tx_pkts_retry_exhausted", ltoh32(sta->tx_pkts_retry_exhausted));
			fdt_setprop_u32(hal_response, offset_sta, "rx_pkts_retried", ltoh32(sta->rx_pkts_retried));
#ifdef WL_EAP_STATS
			fdt_setprop_u32(hal_response, offset_sta, "tx_mgmt_pkts", ltoh32(sta->tx_mgmt_pkts));
			fdt_setprop_u32(hal_response, offset_sta, "tx_ctl_pkts", ltoh32(sta->tx_ctl_pkts));
			fdt_setprop_u32(hal_response, offset_sta, "rx_mgmt_pkts", ltoh32(sta->rx_mgmt_pkts));
			fdt_setprop_u32(hal_response, offset_sta, "rx_ctl_pkts", ltoh32(sta->rx_ctl_pkts));
#endif /* WL_EAP_STATS */
			fdt_setprop_u32(hal_response, offset_sta, "tx_pkts_acked", (ltoh32(sta->tx_pkts_total) - ltoh32(sta->tx_pkts_retry_exhausted)));
		}
		rs_ht_mcs = rateset_adv->rsv2.mcs;
		rs_vht_mcs = rateset_adv->rsv2.vht_mcs;
		rs_he_mcs = rateset_adv->rsv2.he_mcs;
#if WL_EHT_IOCTL_VER >= 2
		if (sta->flags & WL_STA_EHT_CAP) {
			rs_eht_mcs = &sta->adv_eht_mcs;
		}
#endif /* WL_EHT_IOCTL_VER */

		bas_wlhal_get_htmcsset(hal_response, offset_sta, (char *)rs_ht_mcs);
		bas_wlhal_get_mcsset(hal_response, offset_sta, (uint16 *)rs_vht_mcs, VHT);
		if (rs_he_mcs && rs_he_mcs[0] != 0xffff) {
			bas_wlhal_get_hemcsnss(hal_response, offset_sta, (uint16 *)rs_he_mcs);
		}
		if (rs_eht_mcs != NULL) {
			bas_wlhal_get_eht_rateset(hal_response, offset_sta, rs_eht_mcs);
		}

		fdt_setprop_u32(hal_response, offset_sta, "smoothed_rssi", srssi);
		offset_tx_nrate = fdt_add_subnode(hal_response, offset_sta, "tx_nrate");
		bas_wlhal_get_nrate(hal_response, offset_tx_nrate, ltoh32(sta->tx_rspec), WLC_IOCTL_VERSION);
		offset_rx_nrate = fdt_add_subnode(hal_response, offset_sta, "rx_nrate");
		bas_wlhal_get_nrate(hal_response, offset_rx_nrate, ltoh32(sta->rx_rspec), WLC_IOCTL_VERSION);
		bas_wlhal_get_wnm(hal_response, offset_sta, sta->wnm_cap);
		if (sta->len >= STRUCT_SIZE_THROUGH(sta, sta_vendor_oui)) {
			int offset_vendor_oui = fdt_add_subnode(hal_response, offset_sta, "vendor_oui");
			int max_oui = sta->sta_vendor_oui.count < WLC_MAX_ASSOC_OUI_NUM ? sta->sta_vendor_oui.count : WLC_MAX_ASSOC_OUI_NUM;
			fdt_setprop_u32(hal_response, offset_vendor_oui, "count", max_oui);
			fdt_setprop_u32(hal_response, offset_vendor_oui, "oui_len", DOT11_OUI_LEN);
			fdt_setprop(hal_response, offset_vendor_oui, "data", (void *)sta->sta_vendor_oui.oui, max_oui * DOT11_OUI_LEN);
		}
		if (sta->len >= STRUCT_SIZE_THROUGH(sta, link_bw)) {
			switch (sta->link_bw) {
			case (WL_RSPEC_BW_20MHZ >> WL_RSPEC_BW_SHIFT):
				bw_rspec = WL_RSPEC_BW_20MHZ;
				sgi = (sta->ht_capabilities & WL_STA_CAP_SHORT_GI_20) ? 1 : 0;
				break;
			case (WL_RSPEC_BW_40MHZ >> WL_RSPEC_BW_SHIFT):
				bw_rspec = WL_RSPEC_BW_40MHZ;
				sgi = (sta->ht_capabilities & WL_STA_CAP_SHORT_GI_40) ? 1 : 0;
				break;
			case (WL_RSPEC_BW_80MHZ >> WL_RSPEC_BW_SHIFT):
				bw_rspec = WL_RSPEC_BW_80MHZ;
				sgi = (sta->vht_flags & WL_STA_SGI80) ? 1 : 0;
				break;
			case (WL_RSPEC_BW_160MHZ >> WL_RSPEC_BW_SHIFT):
				bw_rspec = WL_RSPEC_BW_160MHZ;
				sgi = (sta->vht_flags & WL_STA_SGI160) ? 1 : 0;
				break;
			case (WL_RSPEC_BW_320MHZ >> WL_RSPEC_BW_SHIFT):
				bw_rspec = WL_RSPEC_BW_320MHZ;
				sgi = (sta->vht_flags & WL_STA_SGI160) ? 1 : 0;
				break;
			default:
				bw_rspec = WL_RSPEC_BW_20MHZ;
				sgi = 0;
				break;
			}
		}

		if (rs_he_mcs && rs_he_mcs[0] != 0xffff) {
			int bw_idx, nss_idx;
			uint rx_mcs;
			uint16 he_rxmcsmap;

			for (bw_idx = 2; (bw_idx >= 0) && (!mcs_valid);  bw_idx--) {
				he_rxmcsmap = ltoh16(rs_he_mcs[(bw_idx * 2) + 1]);
				for (nss_idx = HE_CAP_MCS_MAP_NSS_MAX;
				    (nss_idx > 0) && (!mcs_valid); nss_idx--) {
					rx_mcs = HE_MCS_MAP_GET_MCS(nss_idx, he_rxmcsmap);

					if (rx_mcs == HE_CAP_MAX_MCS_0_11) {
						mcs = 11, nss = nss_idx;
						mcs_valid = TRUE;
						break;
					} else if (rx_mcs == HE_CAP_MAX_MCS_0_9) {
						mcs = 9, nss = nss_idx;
						mcs_valid = TRUE;
						break;
					} else if (rx_mcs == HE_CAP_MAX_MCS_0_7) {
						mcs = 7, nss = nss_idx;
						mcs_valid = TRUE;
						break;
					}
				}
			}

			sgi = sgi ? WL_RSPEC_HE_1x_LTF_GI_0_8us : WL_RSPEC_HE_2x_LTF_GI_1_6us;
			dcm = 0;
			if (mcs_valid) {
				max_rate = wf_he_mcs_to_rate(mcs, nss,
				    (bw_rspec >> WL_RSPEC_BW_SHIFT), sgi, dcm);
			}
		} else if (rs_vht_mcs && rs_vht_mcs[0]) {
			int nss_idx, mcs_idx;

			for (nss_idx = (VHT_CAP_MCS_MAP_NSS_MAX - 1);
			    (nss_idx >= 0) && (!mcs_valid); nss_idx--) {
				if (rs_vht_mcs[nss_idx]) {
					/* std MCS 0-9 and prop MCS 10-11 */
					for (mcs_idx = 11; (mcs_idx >= 0) &&
					    (!mcs_valid); mcs_idx--) {
						if (isbitset(rs_vht_mcs[nss_idx], mcs_idx)) {
							nss = nss_idx + 1;
							mcs = mcs_idx;
							mcs_valid = TRUE;
						}
					}
				}
			}

			if (mcs_valid) {
				max_rate = wf_ht_vht_mcs_to_kbps(mcs, nss, bw_rspec, sgi);
			}
		} else {
			int nss_idx, mcs_idx = 0;

			for (nss_idx = (MCSSET_LEN * 8) - 1;
			    (nss_idx >= 0) && (!mcs_valid); nss_idx--) {
				if (isset(rs_ht_mcs, nss_idx)) {
					mcs_idx = nss_idx;
					mcs_valid = TRUE;
				}
			}

			nss = GET_11N_MCS_NSS(mcs_idx);
			mcs = mcs_idx % 8;
			if (mcs_valid) {
				max_rate = wf_ht_vht_mcs_to_kbps(mcs, nss, bw_rspec, sgi);
			}
		}
		if (max_rate) {
			fdt_setprop_u32(hal_response, offset_sta, "max_rate_kbps", max_rate);
			fdt_setprop_u32(hal_response, offset_sta, "mcs", mcs);
			fdt_setprop_u32(hal_response, offset_sta, "nss", nss);
			fdt_setprop_string(hal_response, offset_sta, "bw_mhz", _bw[sta->link_bw]);
			fdt_setprop_u32(hal_response, offset_sta, "sgi", sgi);
		}
		bas_wlhal_get_rrm(hal_response, offset_sta, rrm_cap);

		if (sta->len >= STRUCT_SIZE_THROUGH(sta, bands)) {
			bas_wlhal_get_bands(hal_response, offset_sta, sta->bands);
		}
		if (sta->len >= STRUCT_SIZE_THROUGH(sta, tid_map)) {
			bas_wlhal_get_mlo_tid_map_dir(hal_response, offset_sta, sta->tid_map_dir_bmp, sta->tid_map);
		}
		if (sta->len >= STRUCT_SIZE_THROUGH(sta, eml_cap)) {
			fdt_setprop_u32(hal_response, offset_sta, "eml_cap", sta->eml_cap);
		}
		sta_data += sta_info_len;
	}
	return BCME_OK;
} /* bas_wlhal_get_sta_info */
