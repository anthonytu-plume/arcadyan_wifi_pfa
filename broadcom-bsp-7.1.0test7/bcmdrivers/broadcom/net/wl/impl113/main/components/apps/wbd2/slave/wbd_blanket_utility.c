/*
 * WBD Blanket utility for Slave (Linux)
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
 * $Id: wbd_blanket_utility.c 880789 2026-10-19 12:55:39Z $
 */

#include <errno.h>
#include <ctype.h>
#include <sys/ioctl.h>
#include <linux/ethtool.h>
#include <linux/sockios.h>
#include <glob.h>

#include <typedefs.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <shutils.h>
#include <wlutils.h>
#include <wlioctl.h>
#include <bcmendian.h>
#include <common_utils.h>
#include <wlif_utils.h>

#include "wbd.h"
#include "blanket.h"
#include "wbd_shared.h"
#include "wbd_tlv.h"
#include "wbd_blanket_utility.h"
#include "wbd_slave_com_hdlr.h"

/* Helper macro to check if a BSS uses MLO _link<id> hostapd control sockets */
#define WBD_BSS_USES_HAPD_LINK_PATH(info, i5_bss) \
	(WBD_IS_BKT_SLV_HAPD_VER_212((info)->wbd_slave->flags) && \
	I5_BSS_IS_ANY_MLO_ENAB(i5_bss))

/* Disconnect all the STA's connected to the BSS */
static void wbd_blanket_util_disconnect_all_stas_from_bss(i5_dm_bss_type *i5_bss);
/* Start/Stop DPP Chirping Procedure on this Interface */
static void wbd_blanket_util_dpp_start_stop_chirp(char *wpas_prefix, char *ifname, bool start,
	int own, int iter);

/* Get STA link metrics and STA traffic stats. ifname can be NULL. Use ifname from i5_bss */
int wbd_slave_process_get_assoc_sta_metric(char *ifname, unsigned char *bssid,
	i5_dm_clients_type *i5_sta, ieee1905_sta_link_metric *metric,
	ieee1905_sta_traffic_stats *traffic_stats, ieee1905_wifi6_sta_status *wifi6_sta_status,
	ieee1905_vendor_data *out_vndr_tlv)
{
	int ret = WBDE_OK, rssi;
	sta_info_t sta_info;
	wbd_cmd_vndr_assoc_sta_metric_t cmd; /* STA Metric Vndr Data */
	iov_bs_data_counters_t ctr;
	i5_dm_bss_type *i5_bss;
	wbd_assoc_sta_item_t* sta = (wbd_assoc_sta_item_t*)i5_sta->vndr_data;
	uint32 tid, idx, elapsed_time, rx_rate = 0;
	time_t gap, now = time(NULL);
	wbd_info_t *info = wbd_get_ginfo();
	ieee1905_mlo_sta_link_stats link_stats[MLO_MAX_LINKS];
	int i;
	char *mlo_stats_ifname = NULL; /* Interface to use for MLO SCB stats query */
	WBD_ENTER();

	i5_bss = I5_BSS_FROM_CLIENT(i5_sta);

	/* Determine the correct interface for MLO SCB stats. In the forced_inactive scenario the
	 * STA is stored under an alt_bss on a non-main-link interface; the iovar must be issued
	 * on the MAP (main-link) ifname instead.
	 */
	mlo_stats_ifname = i5DmGetMLOStatsIfnameForClient(i5_sta);

	/* get other stats from STA_INFO iovar. */
	ret = blanket_get_sta_info(i5_bss->ifname, (struct ether_addr*)i5_sta->mac, &sta_info);
	WBD_ASSERT_MSG("%s: STA["MACF"] STA_INFO iovar failed. %s\n", i5_bss->ifname,
		ETHERP_TO_MACF(i5_sta->mac), wbderrorstr(ret));

	/* mlo scb_stats is supported for MLO enabled main interface only.
	 * mlo_stats_ifname is set to MAP ifname (normal case: i5_bss->ifname; forced_inactive
	 * alt_bss case: MAP forced_inactive ifname).
	 */
	if (mlo_stats_ifname) {
		i5_sta_mld_affiliated_sta_conf_t *affiliated_sta;
		ieee1905_affiliated_sta_metric *aff_metric;
		uint8 link_id;
		bzero(&link_stats, sizeof(link_stats));
		ret = blanket_get_mlo_link_stats(mlo_stats_ifname, (struct ether_addr *)i5_sta->mac,
			link_stats, MLO_MAX_LINKS);
		WBD_ASSERT();
		/* Update affiliated STA link stats */
		foreach_iglist_item(affiliated_sta, i5_sta_mld_affiliated_sta_conf_t,
			i5_sta->mld_conf->affiliated_stas) {
			aff_metric = &affiliated_sta->affiliated_metric;
			link_id = affiliated_sta->link_id;
			aff_metric->packets_sent = link_stats[link_id].tx_pkts;
			aff_metric->packets_recv = link_stats[link_id].rx_pkts;
			aff_metric->tx_packet_err = link_stats[link_id].tx_failures;
			aff_metric->tx_pkts_total = link_stats[link_id].tx_pkts_total;
			aff_metric->tx_rate = (link_stats[link_id].tx_rspec == -1) ? 0 :
				link_stats[link_id].tx_rspec / 1000;
			aff_metric->rx_rate = (link_stats[link_id].rx_rspec == -1) ? 0 :
				link_stats[link_id].rx_rspec / 1000;
			aff_metric->packets_recv_mcast = link_stats[link_id].rx_mcast_pkts;
			aff_metric->bytes_recv = link_stats[link_id].rx_bytes;
			aff_metric->mcast_bytes_recv = link_stats[link_id].rx_mcast_bytes;
			aff_metric->utilization_recv = (unsigned int)(dtoh32(sta_info.in) * 1000);
			aff_metric->utilization_tx = (unsigned int)(dtoh32(sta_info.in) * 1000);

			/* Traffic stats will have combined traffic of all the links for MLO STA */
			traffic_stats->bytes_recv += aff_metric->bytes_recv;
			traffic_stats->packets_sent += aff_metric->packets_sent;
			traffic_stats->packets_recv += aff_metric->packets_recv;
			traffic_stats->tx_packet_err += aff_metric->tx_packet_err;
		}
	} else if (I5_CLIENT_IS_PSEUDO_MLO(i5_sta)) {
		/* For pseudo MLO client, use the sta_info stats */
		i5_sta_mld_affiliated_sta_conf_t *affiliated_sta;
		ieee1905_affiliated_sta_metric *aff_metric;
		foreach_iglist_item(affiliated_sta, i5_sta_mld_affiliated_sta_conf_t,
				i5_sta->mld_conf->affiliated_stas) {
			aff_metric = &affiliated_sta->affiliated_metric;
			aff_metric->packets_sent = (unsigned int)dtoh32(sta_info.tx_pkts);
			aff_metric->packets_recv = (unsigned int)dtoh32(sta_info.rx_ucast_pkts);
			aff_metric->tx_packet_err = (unsigned int)dtoh32(sta_info.tx_failures);
			aff_metric->tx_pkts_total = (unsigned int)dtoh32(sta_info.tx_tot_pkts);
			aff_metric->tx_rate = (unsigned int)(dtoh32(sta_info.tx_rate) / 1000);
			aff_metric->rx_rate = (unsigned int)(dtoh32(sta_info.rx_rate) / 1000);
			aff_metric->bytes_recv = (uint64)dtoh64(sta_info.rx_ucast_bytes);
			aff_metric->bytes_sent = (uint64)dtoh64(sta_info.tx_ucast_bytes);
		}
	}

	if (metric) {
		if (mlo_stats_ifname) {
			bool link_rssi_valid = FALSE;

			for (i = 0; i < MLO_MAX_LINKS; i++) {
				if (WBD_RSSI_VALID(link_stats[i].rssi)) {
					metric->rcpi[i] = (unsigned char)(WBD_RSSI_TO_RCPI(
						link_stats[i].rssi));
					link_rssi_valid = TRUE;
				} else {
					metric->rcpi[i] = 0;
				}
			}
			/* If none of the MLO link RSSI are valid, fallback to main legacy RSSI */
			if (link_rssi_valid == FALSE) {
				ret = blanket_get_rssi(i5_bss->ifname,
					(struct ether_addr*)i5_sta->mac, &rssi);
				WBD_ASSERT();
				metric->rcpi[0] = (unsigned char)(WBD_RSSI_TO_RCPI(rssi));
			}
		} else {
			ret = blanket_get_rssi(i5_bss->ifname, (struct ether_addr*)i5_sta->mac,
				&rssi);
			WBD_ASSERT();
			if (I5_CLIENT_IS_PSEUDO_MLO(i5_sta)) {
				/* Pseudo MLO client is single-link; populate RCPI only for the
				 * active link, identified by the affiliated STA's link_id.
				 * Use affiliated_sta->link_id (uint8, same source used everywhere
				 * else in this function) rather than deriving it through
				 * I5_IFR_FROM_CLIENT to avoid an unchecked int8 array index.
				 */
				i5_sta_mld_affiliated_sta_conf_t *aff_sta =
					(i5_sta_mld_affiliated_sta_conf_t *)
					dll_head_p(&i5_sta->mld_conf->affiliated_stas.head);
				if (!dll_end(&i5_sta->mld_conf->affiliated_stas.head,
						(dll_t *)aff_sta) &&
						aff_sta->link_id < MLO_MAX_LINKS) {
					metric->rcpi[aff_sta->link_id] =
						(unsigned char)(WBD_RSSI_TO_RCPI(rssi));
				} else {
					WBD_ERROR("Pseudo MLO STA["MACF"] no valid affiliated STA "
							"entry; falling back to rcpi[0]\n",
						ETHERP_TO_MACF(i5_sta->mac));
					metric->rcpi[0] = (unsigned char)(WBD_RSSI_TO_RCPI(rssi));
				}
			} else {
				metric->rcpi[0] = (unsigned char)(WBD_RSSI_TO_RCPI(rssi));
			}
		}

		metric->uplink_rate = (unsigned int)(dtoh32(sta_info.rx_rate) / 1000);
		metric->downlink_rate = (unsigned int)(dtoh32(sta_info.tx_rate) / 1000);
		metric->last_data_uplink_rate = (unsigned int)(dtoh32(sta_info.rx_rate) / 1000);
		metric->last_data_downlink_rate = (unsigned int)(dtoh32(sta_info.tx_rate) / 1000);
		metric->utilization_recv = (unsigned int)(dtoh32(sta_info.in) * 1000);
		metric->utilization_tx = (unsigned int)(dtoh32(sta_info.in) * 1000);

		WBD_INFO("Ifname[%s] BSS["MACDBG"] STA["MACDBG"] RCPI[%d (%d)]  Downlink[%u] "
			"Uplink[%u] \n", i5_bss->ifname, MAC2STRDBG(bssid), MAC2STRDBG(i5_sta->mac),
			metric->rcpi[0], WBD_RCPI_TO_RSSI(metric->rcpi[0]),
			metric->downlink_rate, metric->uplink_rate);
	}

	/* Fill Traffic stats */
	if (traffic_stats) {
		/* Should unicast traffic only be used in Associated STA Traffic Stats TLV ? */
		if (WBD_IS_ONLY_UC_IN_TRAFFIC_STATS(wbd_get_ginfo()->wbd_slave->flags)) {
			traffic_stats->bytes_sent = (uint64)dtoh64(sta_info.tx_ucast_bytes);
			/* For MLO STA, its filled from affiliated metrics */
			if (!I5_CLIENT_IS_MLO(i5_sta)) {
				traffic_stats->bytes_recv = (uint64)dtoh64(sta_info.rx_ucast_bytes);
				traffic_stats->packets_sent =
					(unsigned int)dtoh32(sta_info.tx_pkts);
				traffic_stats->packets_recv =
					(unsigned int)dtoh32(sta_info.rx_ucast_pkts);
			}
		} else {
			traffic_stats->bytes_sent = (uint64)dtoh64(sta_info.tx_tot_bytes);
			/* For MLO STA, its filled from affiliated metrics */
			if (!I5_CLIENT_IS_MLO(i5_sta)) {
				traffic_stats->bytes_recv = (uint64)dtoh64(sta_info.rx_tot_bytes);
				traffic_stats->packets_sent =
					(unsigned int)dtoh32(sta_info.tx_tot_pkts);
				traffic_stats->packets_recv =
					(unsigned int)dtoh32(sta_info.rx_tot_pkts);
			}
		}

		/* For MLO STA, its filled from affiliated metrics */
		if (!I5_CLIENT_IS_ANY_MLO(i5_sta)) {
			traffic_stats->tx_packet_err = (unsigned int)dtoh32(sta_info.tx_failures);
		}
		traffic_stats->rx_packet_err = (unsigned int)dtoh32(sta_info.rx_decrypt_failures);
		traffic_stats->retransmission_count =
			(unsigned int)dtoh32(sta_info.tx_pkts_retries);

		WBD_INFO("Ifname[%s] BSS["MACDBG"] STA["MACDBG"] BytesSent[%llu] BytesRecv[%llu] "
			"PacketsSent[%u] PacketsRecv[%u] TxPacketErrors[%u] RxPacketErrors[%u] "
			"RetransmissionCount[%u]\n",
			i5_bss->ifname, MAC2STRDBG(bssid), MAC2STRDBG(i5_sta->mac),
			traffic_stats->bytes_sent, traffic_stats->bytes_recv,
			traffic_stats->packets_sent, traffic_stats->packets_recv,
			traffic_stats->tx_packet_err, traffic_stats->rx_packet_err,
			traffic_stats->retransmission_count);
	}

	if (wifi6_sta_status) {
		idx = 0;
		for (tid = 0; tid < IEEE1905_STA_MAX_NUM_TID; tid++) {
			if (sta_info.queue_size.update_time[tid] != 0) {
				elapsed_time = sta_info.queue_size.current_time -
					sta_info.queue_size.update_time[tid];
				WBD_INFO("TID[%u] Q[0x%x] elapsed time[%u]\n",
					tid, sta_info.queue_size.qsize[tid], elapsed_time);
				wifi6_sta_status->tid[idx] = tid;
				wifi6_sta_status->queue_size[idx] = sta_info.queue_size.qsize[tid];
				idx++;
			}
		}
		wifi6_sta_status->number_of_tid = idx;
	}

	/* sta can be NULL for the affiliated STA */
	if (out_vndr_tlv && sta) {

		gap = now - sta->stats.active;

		/* Initialize Vendor Specific Associated STA Link Metrics */
		bzero(&cmd, sizeof(cmd));

		/* Fill Vendor Specific Associated STA Link Metrics */
		cmd.num_bss = 1;
		eacopy(bssid, cmd.src_bssid);
		eacopy(i5_sta->mac, cmd.sta_mac);

		/* Get the tx failures only if it is not got from the driver within TBSS time */
		if (sta->stats.active > 0 && gap < info->max.tm_wd_tbss) {
			cmd.vndr_metrics.tx_failures = sta->stats.tx_failures;
			cmd.vndr_metrics.tx_tot_failures = sta->stats.tx_tot_failures;
			WBD_DEBUG("active[%lld] gap[%lld] Old Txfailures[%d] TxTotFailures[%d]\n",
				(long long)sta->stats.active, (long long)gap,
				sta->stats.tx_failures, (uint32)sta->stats.tx_tot_failures);
		} else {
			sta->stats.old_tx_tot_failures = sta->stats.tx_tot_failures;
			sta->stats.tx_tot_failures = (uint32)dtoh32(sta_info.tx_failures);

			if (sta->stats.tx_tot_failures >= sta->stats.old_tx_tot_failures) {
				sta->stats.tx_failures =
					sta->stats.tx_tot_failures - sta->stats.old_tx_tot_failures;
			} else {
				sta->stats.tx_failures = (-1) - sta->stats.old_tx_tot_failures
					+ sta->stats.tx_tot_failures + 1;
			}

			cmd.vndr_metrics.tx_failures = 0;
			cmd.vndr_metrics.tx_tot_failures = sta->stats.tx_tot_failures;
		}

		/* Get the bs_data only if it is not got from the driver within TBSS time */
		if (sta->stats.active > 0 && gap < info->max.tm_wd_tbss) {
			/* Use the old data */
			cmd.vndr_metrics.idle_rate = (uint32)(sta->stats.idle_rate);
			WBD_DEBUG("active[%lld] gap[%lld] Old DataRate[%d]\n",
				(long long)sta->stats.active, (long long)gap, sta->stats.idle_rate);
		} else {
			bzero(&ctr, sizeof(ctr));
			if (blanket_get_bs_data_counters(i5_bss->ifname,
				(struct ether_addr*)i5_sta->mac, &ctr) == WBDE_OK) {

				/* Calculate Data rate */
				sta->stats.idle_rate = (ctr.time_delta) ?
					((ctr.throughput * 8000) / ctr.time_delta) : 0;

				if (dtoh32(sta_info.rx_tot_pkts) > sta->stats.rx_tot_pkts) {
					/* rx_rate shall be aggregated into datarate calculation */
					if (dtoh64(sta_info.rx_tot_bytes) >
						sta->stats.rx_tot_bytes) {
						gap = now - sta->stats.active;
						if (gap > 0) {
							rx_rate = (((dtoh64(sta_info.rx_tot_bytes) -
								sta->stats.rx_tot_bytes) * 8) /
								(gap * 1000));
							sta->stats.idle_rate += rx_rate;
						}
					}
				}
				WBD_DEBUG("BSS["MACDBG"] STA["MACDBG"] datarate[%d]\n",
					MAC2STRDBG(bssid), MAC2STRDBG(i5_sta->mac),
					sta->stats.idle_rate);

				sta->stats.rx_tot_pkts = (uint32)dtoh32(sta_info.rx_tot_pkts);
				sta->stats.rx_tot_bytes = (uint64)dtoh64(sta_info.rx_tot_bytes);
				cmd.vndr_metrics.idle_rate = (uint32)(sta->stats.idle_rate);
			}
		}
		if (sta->band & (WBD_BAND_LAN_5GL | WBD_BAND_LAN_5GH)) {
			cmd.vndr_metrics.sta_cap |= WBD_TLV_ASSOC_STA_CAPS_BAND_5G;
		}
		if (sta->band & WBD_BAND_LAN_6G) {
			cmd.vndr_metrics.sta_cap |= WBD_TLV_ASSOC_STA_CAPS_BAND_6G;
		}

		/* Encode Vendor Specific TLV : Associated STA Link Metrics Vendor Data to send */
		wbd_tlv_encode_vndr_assoc_sta_metrics((void*)&cmd, out_vndr_tlv->vendorSpec_msg,
			&(out_vndr_tlv->vendorSpec_len));

		/* Update the active timestamp */
		if (gap >= info->max.tm_wd_tbss) {
			sta->stats.active = now;
		}
	}
end:
	WBD_EXIT();
	return ret;
}

/* Update BSS capability for all BSS in a interface */
void
wbd_slave_update_bss_capability(i5_dm_interface_type *i5_ifr)
{
	int ret = WBDE_OK;
	wl_bss_info_t *bss_info;
	i5_dm_bss_type *i5_bss;
	wbd_bss_item_t *bss_vndr_data;
	uint8 phytype;
	uint32 bssid_info;
	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(i5_ifr, WBDE_INV_ARG);

	/* Traverse BSS List */
	foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr->bss_list) {

		bss_vndr_data = (wbd_bss_item_t*)i5_bss->vndr_data;
		if (bss_vndr_data == NULL) {
			WBD_WARNING("BSS["MACDBG"] Vendor Data NULL\n", MAC2STRDBG(i5_bss->BSSID));
			continue;
		}

		bssid_info = 0;
		phytype = 0;

		/* Get BSS Info */
		ret = blanket_get_bss_info(i5_bss->ifname, &bss_info);
		if (ret != WBDE_OK) {
			continue;
		}

		/* Get the BSSID Information */
		if (blanket_get_bssid_info_field(i5_bss->ifname, bss_info, &bssid_info)
			== WBDE_OK) {
			bss_vndr_data->bssid_info = bssid_info;
		}

		if (blanket_get_phy_type(i5_bss->ifname, bss_info, &phytype) == WBDE_OK) {
			bss_vndr_data->phytype = phytype;
		}

		WBD_INFO("BSS["MACDBG"] bssid_info[0x%x] phytype[0x%x]\n",
			MAC2STRDBG(i5_bss->BSSID), bssid_info, phytype);
	}

end:
	WBD_EXIT();
}

/* STA has Associated or Disassociated on this device */
i5_dm_clients_type*
blanket_sta_assoc_disassoc(struct ether_addr *bssid, struct ether_addr *mac,
	i5_assoc_disassoc_fn_arg_t *args)
{
	return (ieee1905_sta_assoc_disassoc((unsigned char*)bssid, (unsigned char*)mac, args));
}

/* STA assoc Failed connection */
int
blanket_sta_assoc_failed_connection(struct ether_addr *bssid,
	struct ether_addr *mac, uint16 status, uint16 reason)
{
	return ieee1905_sta_assoc_failed_connection((unsigned char *)bssid,
		(unsigned char *)mac, status, reason);
}

/* Add STA entry in a BSS, after checking STA info Flags
 * return : 0 if STA gets added successfully, -1 if STA add fails
 */
static int
blanket_add_sta_checking_stainfo_flags(char *ifname, struct ether_addr *bssid,
	struct ether_addr *sta_mac, bool add_aff_stas, i5_dm_bss_type *i5_frcd_inact_main_alt_bss,
	i5_dm_clients_type **out_i5_assoc_sta)
{
	int ret = 0, sta_added = -1;
	sta_info_t sta_info;
	unsigned char *sta_mld = NULL;
	i5_dm_clients_type *i5_sta = NULL;
	i5_dm_device_type *i5_device = i5DmGetSelfDevice();
	i5_dm_interface_type *i5_ifr = NULL;
	i5_dm_bss_type *i5_bss = NULL;
	i5_assoc_disassoc_fn_arg_t args = {0};
	wbd_slave_assoc_frames_t *assoc_frame;
	WBD_ENTER();

	/* Get STA Info */
	ret = blanket_get_sta_info(ifname, sta_mac, &sta_info);
	WBD_ASSERT_MSG("%s: STA["MACF"] STA_INFO iovar failed. %s\n", ifname,
		ETHERP_TO_MACF(sta_mac), wbderrorstr(ret));

	/* Get the time elapsed since the assoc */
	args.time_elapsed = (unsigned short)dtoh32(sta_info.in);
	WBD_INFO("%s: STA["MACF"] STA_INFO Flags[0x%x]\n", ifname,
		ETHERP_TO_MACF(sta_mac), sta_info.flags);

	/* Add STA back to WBD only if it has all 3 Flags are Enabled, else avoid */
	if (!((sta_info.flags & WL_STA_AUTHE) &&
		(sta_info.flags & WL_STA_ASSOC) &&
		(sta_info.flags & WL_STA_AUTHO))) {
		WBD_WARNING("%s: STA["MACF"] is unauthorized and in process of deletion. "
			"STA_INFO Flags[0x%x] Avoid adding it to BSS["MACF"]\n", ifname,
			ETHERP_TO_MACF(sta_mac), sta_info.flags,
			ETHERP_TO_MACF(bssid));
		goto end;
	}

	/* Skip STAs whose scb is still transient - created via a UHR ST (Seamless Transition)
	 * roam prep request but not yet confirmed complete by firmware
	 * (WLC_E_ASSOC_ROAM_CMPLT_IND not yet seen). Adding it now (e.g. because wbd_slave
	 * (re)started while the roam was still in progress, or this periodic assoclist
	 * reconciliation ran mid-roam) would push a premature Topology Notification and make
	 * the source AP tear down its still-live SCB.
	 */
	if (sta_info.flags2 & WL_STA2_UHR_ST_ROAM_INPROGRESS) {
		WBD_INFO("%s: STA["MACF"] UHR ST roam in progress. Skip adding to BSS["MACF"] "
			"until roam completes\n", ifname, ETHERP_TO_MACF(sta_mac),
			ETHERP_TO_MACF(bssid));
		goto end;
	}

	/* If STA is MLO */
	if (sta_info.flags & WL_STA_MLO_CAP) {

		sta_mld = (unsigned char *)&sta_info.peer_mld;

		if (i5_frcd_inact_main_alt_bss) {
			i5_bss = i5_frcd_inact_main_alt_bss;
		} else {
			/* If BSS & IFR for BSSID not Found, Skip adding MLO STA */
			i5_bss = wbd_ds_get_i5_bss_in_device(i5_device, (unsigned char*)bssid, &ret);
			if (!i5_bss) {
				WBD_WARNING("Self BSS not found for BSSID["MACF"], Skip\n",
					ETHERP_TO_MACF(bssid));
				goto end;
			}
		}
		i5_ifr = (i5_dm_interface_type*)WBD_I5LL_PARENT(i5_bss);

		/* WBD is avoiding STA link in Aux as  MLO STA. Instead it is added to the MLO STA
		 * in Main as affiliated STA.
		 * Also, Alternate Aux BSS for the forced inactive main should be considered as
		 * Main here. Because, his function is getting called to add the MLO STA associated
		 * to the forced inactive main. Here WBD passes the BSSID of the alternate BSS(Which
		 * will be AUX bcoz the main BSS will not be present in datamodel).
		 */
		if (!I5_IFR_IS_MAIN_LINK(i5_ifr) && !i5_frcd_inact_main_alt_bss) {
			WBD_INFO("[%s] is not Main MLO BSS to add MLO STA["MACF"], Skip\n",
				ifname, ETHERP_TO_MACF(sta_mac));
			if (add_aff_stas) {
				/* Add this MAC address as affiliated STA */
				i5_sta = wbd_ds_find_sta_in_device(i5_device, sta_mld, &ret);
				if (i5_sta) {
					WBD_INFO("Adding affiliated STA["MACF"] BSSID["MACF"] for "
						"MLD["MACF"]\n",
						ETHERP_TO_MACF(sta_mac), ETHERP_TO_MACF(bssid),
						ETHERP_TO_MACF(sta_mld));
					(void)i5DmAddAffiliatedSTAtoSTAMLD(i5_sta->mld_conf,
						(uint8*)sta_mac, (uint8*)bssid, i5_ifr->link_id);
				} else {
					WBD_WARNING("MLO STA["MACF"] not in assoclist in "
						"Self Device. Cannot add affiliated STA\n",
						ETHERP_TO_MACF(sta_mld));
				}
			}
			goto end;
		}

		/* If MLO STA entry already present, Skip adding MLO STA */
		i5_sta = wbd_ds_find_sta_in_device(i5_device, sta_mld, &ret);
		if ((ret == 0) && i5_sta) {
			WBD_INFO("MLO STA["MACF"] already in assoclist in Self Device, Skip\n",
				ETHERP_TO_MACF(sta_mac));
			goto end;
		}

		args.flags |= I5_AS_FLG_MLO;
	} else if (sta_info.flags2 & WL_STA_PSEUDO_MLO_CAP) {

		/* If STA is Pseudo MLO */
		sta_mld = (unsigned char *)&sta_info.peer_mld;
		args.flags |= I5_AS_FLG_PSEUDO_MLO;
	}

	WBD_WARNING("%s: Attempt to add entry of STA["MACF"] in BSS["MACF"] "
		"by raising an ASSOC event.\n",
		ifname, ETHERP_TO_MACF(sta_mac), ETHERP_TO_MACF(bssid));

	/* Find the assoc frame stored in the list for this STA */
	if ((assoc_frame = wbd_slave_find_sta_in_assoc_frame_list(sta_mac))) {
		WBD_INFO("Found assoc frame for STA["MACF"]\n", ETHERP_TO_MACF(sta_mac));
		args.assoc_frame = assoc_frame->frame;
		args.assoc_frame_len = assoc_frame->frame_len;
	}

	args.flags |= I5_AS_FLG_ASSOC;
	/* sta_mac is MLD MAC for MLO clients */
	i5_sta = blanket_sta_assoc_disassoc(bssid,
		(sta_mld ? (struct ether_addr *)sta_mld : sta_mac), &args);

	if ((args.ret == 0) && i5_sta) {
		sta_added = 0;
		if (sta_info.flags2 & WL_STA_PSEUDO_MLO_CAP) {
			WBD_INFO("Adding affiliated STA["MACF"] BSSID["MACF"] for "
				"MLD["MACF"]\n",
				ETHER_TO_MACF(sta_info.ea), ETHERP_TO_MACF(bssid),
				ETHERP_TO_MACF(sta_mld));
			i5_bss = (i5_dm_bss_type*)WBD_I5LL_PARENT(i5_sta);
			(void)i5DmAddAffiliatedSTAtoSTAMLD(i5_sta->mld_conf,
				(uint8*)&sta_info.ea, (uint8*)bssid, I5_BSS_GET_LINK_ID(i5_bss));
		}
	}
end:
	if (out_i5_assoc_sta) {
		*out_i5_assoc_sta = i5_sta;
	}

	WBD_WARNING("%s: Attempt to add entry of STA["MACF"] in BSS["MACF"] "
		": %s\n", ifname, ETHERP_TO_MACF(sta_mac),
		ETHERP_TO_MACF(bssid), wbderrorstr(sta_added));
	WBD_EXIT();
	return sta_added;
}

/* Add All STA's Currently Associated with the BSS */
int
blanket_add_all_associated_stas(char *ifname, struct ether_addr *bssid, bool add_aff_stas,
	i5_dm_bss_type *i5_frcd_inact_main_alt_bss)
{
	int ret = 0;
	int iter_sta;
	struct maclist* list = NULL;
	WBD_ENTER();

	list = (struct maclist*)wbd_malloc(WLC_IOCTL_MAXLEN, &ret);
	WBD_ASSERT();

	/* Fill assoc sta list if any */
	ret =  blanket_get_assoclist(ifname, list, WLC_IOCTL_MAXLEN);
	WBD_ASSERT();

	for (iter_sta = 0; iter_sta < list->count; iter_sta++) {

		/* Add STA entry in a BSS, after checking STA info Flags */
		blanket_add_sta_checking_stainfo_flags(ifname, bssid,
			&list->ea[iter_sta], add_aff_stas, i5_frcd_inact_main_alt_bss, NULL);
	}

end:
	if (list) {
		free(list);
	}

	WBD_EXIT();
	return ret;
}

/* Add all the associated STAs associated to the forced inactive main(Main AP not part of MLD) */
int
blanket_add_all_associated_stas_from_forced_inactive_main(void)
{
	int ret = WBDE_OK;
	i5_frcd_inact_main_t *frcd_inact_main;
	i5_dm_network_topology_type *i5_topology = ieee1905_get_datamodel();
	i5_dm_device_type *selfdevice = i5DmGetSelfDevice();
	i5_dm_bss_type *i5_frcd_inact_main_alt_bss; /* Alternate BSS for the forced inactive main */
	WBD_ENTER();

	/* Traverse each forced inactive list */
	foreach_iglist_item(frcd_inact_main, i5_frcd_inact_main_t, i5_topology->frcd_inact_main) {

		WBD_INFO("For forced inative BSS %s add the All the associated STAs\n",
			frcd_inact_main->ifname);
		if (frcd_inact_main->alt_bss) {
			i5_frcd_inact_main_alt_bss = frcd_inact_main->alt_bss;
		} else {
			i5_frcd_inact_main_alt_bss = i5DmFindMatchingBSSForForcedInactiveMain(
				selfdevice, frcd_inact_main->mld_unit);
			frcd_inact_main->alt_bss = i5_frcd_inact_main_alt_bss;
		}

		if (i5_frcd_inact_main_alt_bss) {
			WBD_INFO("for %s alternate bss is %s\n",
				frcd_inact_main->ifname, i5_frcd_inact_main_alt_bss->ifname);
			ret = blanket_add_all_associated_stas(frcd_inact_main->ifname,
				(struct ether_addr *)i5_frcd_inact_main_alt_bss->BSSID, TRUE,
				i5_frcd_inact_main_alt_bss);
		} else {
			WBD_WARNING("%s: Alternate bss not found for mld unit %d\n",
				frcd_inact_main->ifname, frcd_inact_main->mld_unit);
		}
	}

	WBD_EXIT();
	return ret;
}

/* Check if a STA is in assoclist of the BSS or not. Add if present.
* return : 0 if STA gets added successfully, -1 if STA add fails
*/
int
blanket_check_and_add_sta_from_assoclist(char *ifname, struct ether_addr *bssid,
	struct ether_addr *sta_mac, i5_dm_clients_type **out_i5_assoc_sta)
{
	int ret = 0;
	int iter_sta, sta_added = -1;
	struct maclist* list = NULL;
	i5_dm_bss_type *i5_bss;
	i5_dm_clients_type *i5_assoc_sta;
	WBD_ENTER();

	/* Choose BSS based on BSSID */
	WBD_DS_GET_I5_SELF_BSS((unsigned char*)bssid, i5_bss, &ret);
	WBD_ASSERT_MSG("BSS["MACF"] %s\n", ETHERP_TO_MACF(bssid), wbderrorstr(ret));

	/* If STA already found do not raise event */
	if ((i5_assoc_sta = wbd_ds_find_sta_in_bss_assoclist(i5_bss, sta_mac, &ret, NULL))) {
		if (out_i5_assoc_sta) {
			*out_i5_assoc_sta = i5_assoc_sta;
		}
		WBD_INFO("%s: Entry for associated STA "MACF" is already present in BSS "MACF". "
			"Skip adding\n", ifname, ETHERP_TO_MACF(sta_mac), ETHERP_TO_MACF(bssid));
		goto end;
	}

	list = (struct maclist*)wbd_malloc(WLC_IOCTL_MAXLEN, &ret);
	WBD_ASSERT();

	/* Fill assoc sta list if any */
	ret =  blanket_get_assoclist(ifname, list, WLC_IOCTL_MAXLEN);
	WBD_ASSERT();

	for (iter_sta = 0; iter_sta < list->count; iter_sta++) {

		if (eacmp(sta_mac, &list->ea[iter_sta]) != 0) {
			continue;
		}

		/* Add STA entry in a BSS, after checking STA info Flags */
		sta_added = blanket_add_sta_checking_stainfo_flags(ifname, bssid,
			&list->ea[iter_sta], FALSE, NULL, out_i5_assoc_sta);
		break;
	}

end:
	if (list) {
		free(list);
	}

	WBD_EXIT();
	return sta_added;
}

/* Get Backhaul Associated STA metrics */
int
wbd_slave_get_backhaul_assoc_sta_metric(char *ifname, i5_dm_clients_type *i5_sta)
{
	int ret = WBDE_OK, rssi;
	sta_info_t sta_info;
	iov_bs_data_counters_t ctr;
	wbd_assoc_sta_item_t* sta = NULL;
	uint32 rx_rate = 0;
	time_t gap, now = time(NULL);
	wbd_info_t *info = wbd_get_ginfo();
	i5_dm_bss_type *i5_bss;
	i5_dm_bss_type *i5_main_bss;
	WBD_ENTER();

	WBD_ASSERT_ARG(i5_sta, WBDE_INV_ARG);
	i5_bss = (i5_dm_bss_type*)WBD_I5LL_PARENT(i5_sta);
	sta = (wbd_assoc_sta_item_t*)i5_sta->vndr_data;
	WBD_ASSERT_ARG(sta, WBDE_INV_ARG);

	gap = now - sta->stats.active;

	ret = blanket_get_rssi(ifname, (struct ether_addr*)i5_sta->mac, &rssi);
	WBD_ASSERT();
	sta->stats.rssi = rssi;

	/* get other stats from STA_INFO iovar */
	ret = blanket_get_sta_info(ifname, (struct ether_addr*)i5_sta->mac, &sta_info);
	WBD_ASSERT_MSG("%s: bSTA["MACF"] STA_INFO iovar failed. %s\n", ifname,
		ETHERP_TO_MACF(i5_sta->mac), wbderrorstr(ret));

	sta->stats.tx_rate = dtoh32(sta_info.tx_rate) / 1000;
	if (I5_CLIENT_IS_ANY_MLO(i5_sta)) {
		i5_dm_interface_type *pdmif = (i5_dm_interface_type*)I5LL_PARENT(i5_bss);
	        i5_dm_device_type *pdevice = (i5_dm_device_type *)I5LL_PARENT(pdmif);
		i5_main_bss = i5DmFindMainMLOBSSFromAuxBSS(pdevice, i5_bss);
		if (i5_main_bss) {
			ieee1905_mlo_sta_link_stats link_stats[MLO_MAX_LINKS];
			int i;

			bzero(&link_stats, sizeof(link_stats));
			ret = blanket_get_mlo_link_stats(i5_main_bss->ifname,
				(struct ether_addr *)i5_sta->mac, link_stats, MLO_MAX_LINKS);
			if (ret == WBDE_OK) {
				sta->stats.tx_rate = 0;
				for (i = 0; i < MLO_MAX_LINKS; i++) {
					sta->stats.tx_rate +=
						(uint32)((link_stats[i].tx_rspec == -1)
						? 0 : link_stats[i].tx_rspec / 1000);
				}
			}
		}
	}
	sta->stats.old_tx_tot_failures = sta->stats.tx_tot_failures;
	sta->stats.tx_tot_failures = (uint32)dtoh32(sta_info.tx_failures);

	if (sta->stats.tx_tot_failures >= sta->stats.old_tx_tot_failures) {
		sta->stats.tx_failures =
			sta->stats.tx_tot_failures - sta->stats.old_tx_tot_failures;
	} else {
		sta->stats.tx_failures = (-1) - sta->stats.old_tx_tot_failures
			+ sta->stats.tx_tot_failures + 1;
	}

	bzero(&ctr, sizeof(ctr));
	if (blanket_get_bs_data_counters(ifname, (struct ether_addr*)i5_sta->mac, &ctr)
		== WBDE_OK) {

		/* Calculate Data rate */
		sta->stats.idle_rate = (ctr.time_delta) ?
			((ctr.throughput * 8000) / ctr.time_delta) : 0;

		if (dtoh32(sta_info.rx_tot_pkts) > sta->stats.rx_tot_pkts) {
			/* rx_rate shall be aggregated into datarate calculation */
			if (dtoh64(sta_info.rx_tot_bytes) > sta->stats.rx_tot_bytes) {
				gap = now - sta->stats.active;
				if (gap > 0) {
					rx_rate = (((dtoh64(sta_info.rx_tot_bytes) -
						sta->stats.rx_tot_bytes) * 8) /
						(gap * 1000));
					sta->stats.idle_rate += rx_rate;
				}
			}
		}

		sta->stats.rx_tot_pkts = (uint32)dtoh32(sta_info.rx_tot_pkts);
		sta->stats.rx_tot_bytes = (uint64)dtoh64(sta_info.rx_tot_bytes);
	}

	WBD_INFO("Ifname[%s] BSS["MACDBG"] STA["MACDBG"] RSSI[%d]  TxRate[%d] "
		"OldTxFailures[%d] TxTotFailures[%d] TxFailures[%d] IdleRate[%d] "
		"RxTotPkts[%d] RxTotBytes[%d]\n",
		ifname, MAC2STRDBG(i5_bss->BSSID), MAC2STRDBG(i5_sta->mac),
		sta->stats.rssi, (int)sta->stats.tx_rate, sta->stats.old_tx_tot_failures,
		sta->stats.tx_tot_failures, sta->stats.tx_failures, sta->stats.idle_rate,
		sta->stats.rx_tot_pkts, (int)sta->stats.rx_tot_bytes);

	/* Update the active timestamp */
	if (gap >= info->max.tm_wd_bh_weakclient) {
		sta->stats.active = now;
	}
end:
	WBD_EXIT();
	return ret;
}

/* Block or unblock backhaul STA assocaition. Incase of block, disassociate all backhaul STAs on
 * the self device
 */
void
wbd_slave_block_unblock_backhaul_sta_assoc(int unblock)
{
	int ret, macmode, mac_filter;
	char maclist_buf[WLC_IOCTL_MAXLEN], prefix[IFNAMSIZ];
	char var[80], tmp[100], *next, *maclist_str = "";
	struct ether_addr *ea;
	maclist_t *maclist = NULL;
	i5_dm_device_type *i5_device = i5DmGetSelfDevice();
	i5_dm_interface_type *iter_ifr;
	i5_dm_bss_type *iter_bss;
	i5_dm_clients_type *iter_sta;
	wbd_bss_item_t *bss_vndr_data;

	/* Loop for all the Interfaces in Device */
	foreach_i5glist_item(iter_ifr, i5_dm_interface_type, i5_device->interface_list) {

		/* Loop for all the BSSs in Interface */
		foreach_i5glist_item(iter_bss, i5_dm_bss_type, iter_ifr->bss_list) {

			bss_vndr_data = (wbd_bss_item_t*)iter_bss->vndr_data;

			/* Only use Backhaul BSS */
			if (!I5_IS_BSS_BACKHAUL(iter_bss->mapFlags)) {
				continue;
			}

			if (unblock) {
				blanket_get_interface_prefix(iter_bss->ifname,
					prefix, sizeof(prefix));

				/* Get MACMODE from NVRAM */
				(void)strcat_r_s(prefix, NVRAM_MACMODE, tmp, sizeof(tmp));
				if (nvram_match(tmp, "deny")) {
					macmode = WLC_MACMODE_DENY;
				} else if (nvram_match(tmp, "allow")) {
					macmode = WLC_MACMODE_ALLOW;
				} else {
					macmode = WLC_MACMODE_DISABLED;
				}

				/* Get MACLIST from NVRAM */
				blanket_get_config_val_str(prefix,
					NVRAM_MACLIST, "", &maclist_str);

				/* Get MAC_FILTER from NVRAM */
				mac_filter = blanket_get_config_val_int(prefix,
					NVRAM_PROBRESP_MF, 0);

			} else {
				macmode = WLC_MACMODE_ALLOW;
				mac_filter = 1;
			}

			macmode = htod32(macmode);
			ret = wl_ioctl(iter_bss->ifname, WLC_SET_MACMODE,
				&macmode, sizeof(macmode));
			WBD_INFO("Ifname[%s] %s BSS["MACDBG"] MACMODE[%d] Flags[%x] ret[%d]\n",
				iter_bss->ifname, unblock ? "Unblocking" : "Blocking",
				MAC2STRDBG(iter_bss->BSSID), macmode, bss_vndr_data->flags, ret);

			bzero(maclist_buf, WLC_IOCTL_MAXLEN);
			maclist = (maclist_t *)maclist_buf;
			maclist->count = 0;
			ea = maclist->ea;
			foreach(var, maclist_str, next) {
				if (((char *)((&ea[1])->octet)) >
					((char *)(&maclist_buf[sizeof(maclist_buf) - 1]))) {
					break;
				}
				if (ether_atoe(var, ea->octet)) {
					maclist->count++;
					ea++;
					WBD_INFO("Ifname[%s] %s BSS["MACDBG"] "
						"MAC[%d]=[%s]\n",
						iter_bss->ifname,
						unblock ? "Unblocking" : "Blocking",
						MAC2STRDBG(iter_bss->BSSID),
						(maclist->count - 1), var);
				}
			}
			maclist->count = htod32(maclist->count);
			ret = wl_ioctl(iter_bss->ifname, WLC_SET_MACLIST,
				maclist, (ETHER_ADDR_LEN * maclist->count + sizeof(uint32)));
			WBD_INFO("Ifname[%s] %s BSS["MACDBG"] MACLIST_CNT[%d] Flags[%x] ret[%d]\n",
				iter_bss->ifname, unblock ? "Unblocking" : "Blocking",
				MAC2STRDBG(iter_bss->BSSID), maclist->count,
				bss_vndr_data->flags, ret);

			ret = wl_iovar_setint(iter_bss->ifname, "probresp_mac_filter", mac_filter);
			WBD_INFO("Ifname[%s] %s BSS["MACDBG"] probresp_mac_filter[%d] Flags[%x] "
				"ret[%d]\n", iter_bss->ifname, unblock ? "UnBlocking" : "Blocking",
				MAC2STRDBG(iter_bss->BSSID), mac_filter, bss_vndr_data->flags, ret);

			/* Disassociate all STAs if we are blocking the bh BSS */
			if (!unblock) {
				/* Loop for all the backhaul Clients in BSS */
				foreach_i5glist_item(iter_sta, i5_dm_clients_type,
					iter_bss->client_list) {
					/* Deauth the STA from current BSS */
					blanket_deauth_sta(iter_bss->ifname,
						(struct ether_addr*)iter_sta->mac,
						DOT11_RC_DEAUTH_LEAVING);
					WBD_INFO("Ifname[%s] BSS["MACDBG"] Disassociate "
						"STA["MACDBG"]\n", iter_bss->ifname,
						MAC2STRDBG(iter_bss->BSSID),
						MAC2STRDBG(iter_sta->mac));
				}
			}
		}
	}
}

/* Enable(BSS Up) or Disable(BSS Down) a BSS. Incase of Disable, disassociate all the STAs
 * associated to it.
 * Note: In this function i5_bss can be NULL. Check for NULL before using it
 */
void
wbd_blanket_util_enable_disable_bss(i5_dm_bss_type *i5_bss, int enable, char *ifname)
{
	int ret, bssidx, isup, unit, subunit;
	WBD_ENTER();

	/* Get BSS index. If subunit is greater than zero then it's a virtual interface and that
	 * will be the BSS index else BSS index will be 0
	 */
	if (get_ifname_unit(ifname, &unit, &subunit) < 0) {
		WBD_WARNING("ifname %s Failed to get BSS index\n", ifname);
		goto end;
	}
	if (subunit > 0) {
		bssidx = subunit;
	} else {
		bssidx = 0;
	}

	isup = blanket_is_bss_enabled(ifname, bssidx);

	if (enable) {
		if (isup) {
			WBD_INFO("ifname %s bssidx %d is already enabled\n",
				ifname, bssidx);
			return;
		}
		ret = blanket_bss_enable(ifname, bssidx);
		WBD_INFO("ifname %s bssidx %d enabled ret %d\n", ifname, bssidx, ret);
	} else {
		if (!isup) {
			WBD_INFO("ifname %s bssidx %d is already disabled\n",
				ifname, bssidx);
			return;
		}
		if (i5_bss) {
			wbd_blanket_util_disconnect_all_stas_from_bss(i5_bss);
		} else {
			WBD_INFO("%s: BSS not present in the data model\n", ifname);
		}
		ret = blanket_bss_disable(ifname, bssidx);
		WBD_INFO("ifname %s bssidx %d Disabled ret %d\n", ifname, bssidx, ret);
	}

end:
	WBD_EXIT();
}

/* Enable(BSS Up) or Disable(BSS Down) All BSS's with matching map_flags on IFR.
 * Incase of Disable, disassociate all the STAs associated to it
 */
void
wbd_blanket_util_enable_disable_all_bss_on_ifr(i5_dm_interface_type *i5_iter_ifr,
	int enable, char *wbd_ifnames, uint16 in_map_flags)
{
	i5_dm_bss_type *i5_bss;
	char ifname[IFNAMSIZ], *next, prefix[IFNAMSIZ + 2];
	i5_frcd_inact_main_t *frcd_inact_main = NULL;
	WBD_ENTER();

	/* For each WBD ifnames enable or disable the fornthaul BSS */
	foreach(ifname, wbd_ifnames, next) {

		uint16 map_flags = 0;
		int bss_enabled = 0;

		/* if this ifname is not part of this interface skip */
		if (strstr(ifname, i5_iter_ifr->ifname) == NULL) {
			continue;
		}

		snprintf(prefix, sizeof(prefix), "%s_", ifname);

		map_flags = blanket_get_config_val_uint(prefix, NVRAM_MAP, 0);
		bss_enabled = blanket_get_config_val_int(prefix, NVRAM_BSS_ENABLED, 0);

		/* This is only for enabled bss with matching map_flags */
		if (!(map_flags & in_map_flags) || !bss_enabled) {
			continue;
		}

		/* In function "wbd_blanket_util_enable_disable_bss" i5_bss pointer is required
		 * only in case to disable the BSS
		 */
		if (!enable) {
			i5_bss = wbd_ds_get_i5_bss_match_ifname_in_ifr(i5_iter_ifr, ifname, NULL);
		} else {
			i5_bss = NULL;
		}

		wbd_blanket_util_enable_disable_bss(i5_bss, enable, ifname);
	}

	if (I5_IFR_IS_MAIN_LINK(i5_iter_ifr)) {
		/* Traverse each forced inactive list */
		foreach_iglist_item(frcd_inact_main, i5_frcd_inact_main_t,
			i5_dm_network_topology.frcd_inact_main) {

			WBD_INFO("forced inactive main ifname[%s] enable[%d]\n",
				frcd_inact_main->ifname, enable);
			wbd_blanket_util_enable_disable_bss(NULL, enable,
				frcd_inact_main->ifname);
		}
	}

	WBD_EXIT();
}

/* Enable(BSS Up) or Disable(BSS Down) All BSS's with matching map_flags.
 * Incase of Disable, disassociate all the STAs associated to it
 */
void
wbd_blanket_util_enable_disable_all_bss(int enable, uint16 map_flags)
{
	i5_dm_device_type *i5_device = i5DmGetSelfDevice();
	i5_dm_interface_type *i5_iter_ifr, *i5_ifr_main = NULL;
	char *wbd_ifnames;
	WBD_ENTER();

	/* Do not continue if the slave is configured to keep the BSS up */
	if (wbd_get_ginfo()->wbd_slave->flags & WBD_BKT_SLV_FLAGS_KEEP_FH_BSS_UP) {
		goto end;
	}

	wbd_ifnames = blanket_nvram_safe_get(WBD_NVRAM_IFNAMES);

	/* First bringup all the BSS on MAIN interface */
	i5_ifr_main = i5DmFindMainMLOLinkInterface();
	if (i5_ifr_main) {
		wbd_blanket_util_enable_disable_all_bss_on_ifr(i5_ifr_main,
			enable, wbd_ifnames, map_flags);
	}

	/* Loop for all the Interfaces in Device */
	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_device->interface_list) {

		if (i5_iter_ifr == i5_ifr_main) {
			continue;
		}

		wbd_blanket_util_enable_disable_all_bss_on_ifr(i5_iter_ifr,
			enable, wbd_ifnames, map_flags);
	}

end:
	WBD_EXIT();
}

/* Disconnect all the STA's connected to the BSS */
static void
wbd_blanket_util_disconnect_all_stas_from_bss(i5_dm_bss_type *i5_bss)
{
	int ret;
	i5_dm_clients_type *i5_iter_sta;
	WBD_ENTER();

	/* Loop for all the Clients in BSS */
	foreach_i5glist_item(i5_iter_sta, i5_dm_clients_type, i5_bss->client_list) {
		/* Deauth the STA from current BSS */
		ret = blanket_deauth_sta(i5_bss->ifname, (struct ether_addr*)i5_iter_sta->mac,
			DOT11_RC_DEAUTH_LEAVING);
		WBD_INFO("Ifname[%s] BSS["MACF"] Disassociate STA["MACF"]. ret %d\n",
			i5_bss->ifname, ETHERP_TO_MACF(i5_bss->BSSID),
			ETHERP_TO_MACF(i5_iter_sta->mac), ret);
	}
	WBD_EXIT();
}

/* Check if the STA is associated or not */
int
wbd_blanket_is_sta_associated(char *ifname)
{
	struct ether_addr bssid;

	/* If the BSSID is not NULL for a interface, then it is connected to upstrem AP */
	if (blanket_get_bssid(ifname, (struct ether_addr*)&bssid) == WBDE_OK) {
		if (!(ETHER_ISNULLADDR((struct ether_addr*)&bssid))) {
			WBD_INFO("ifname[%s] is associated to BSSID["MACF"]\n", ifname,
				ETHER_TO_MACF(bssid));
			return 1;
		}
	}

	return 0;
}

/* Set AP_SCAN in WPA supplicant. Return TRUE if it is set else return FALSE */
int
wbd_blanket_util_set_supplicant_ap_scan(i5_dm_interface_type *i5_ifr, int ap_scan)
{
	bool set_scan = FALSE;
	char tmp[WBD_MAX_SUP_CMD_LEN];
	i5_dm_device_type *i5_self_device = (i5_dm_device_type*)WBD_I5LL_PARENT(i5_ifr);

	if (I5_IS_IFR_BSTA_MLO_ENAB(i5_ifr->flags)) {
		if (i5_ifr == i5DmFindMainMLOLinkInterface()) {
			set_scan = TRUE;
		}
	} else {
		set_scan = TRUE;
		if (isbitset(i5_self_device->power_down_radio_bitmap, i5_ifr->unit)) {
			set_scan = FALSE;
		}
	}

	if (set_scan) {
		snprintf(tmp, sizeof(tmp), "wpa_cli -i %s ap_scan %d", i5_ifr->ifname, ap_scan);
		WBD_INFO("%s\n", tmp);
		system(tmp);
	}

	return set_scan;
}

/* Disable STA roam and VAP up. Mostly when some other connection is available, we need to disable
 * the BSTA roaming in other BSTAs and make the virtual BSS up by setting keep AP to 1
 */
static void
wbd_blanket_util_disable_bh_sta_roam_and_vap_up(i5_dm_interface_type *i5_ifr)
{
	WBD_ENTER();

	WBD_INFO("Disable backhaul STA("MACF") roaming and up virtual APs even if the backhaul "
		"STA is not associated\n", ETHERP_TO_MACF(i5_ifr->InterfaceId));

	blanket_set_keep_ap_up(i5_ifr->ifname, 1); /* VAP UP */
	if (WBD_IS_HAPD_ENABLED(wbd_get_ginfo()->flags)) {
		/* If hostapd is enabled, roaming in firmware is disabled from wlconf. Actual
		 * raoming will be handled by wpa_supplicant. So here raoming in wpa_supplicant
		 * should be disabled
		 */
		wbd_blanket_util_set_supplicant_ap_scan(i5_ifr, 0);
	}
	/* cfg80211_roam IOVAR - disable roaming */
	WBD_INFO("wl -i %s cfg80211_roam 0\n", i5_ifr->ifname);
	blanket_set_cfg80211_roam(i5_ifr->ifname, 0);
	i5_ifr->roam_enabled = FALSE;

	/* Client CSA IOVAR - disable sending client_csa */
	WBD_INFO("wl -i %s client_csa 0\n", i5_ifr->ifname);
	blanket_set_client_csa(i5_ifr->ifname, 0);

	blanket_set_allow_bgdfs_on_apsta(i5_ifr->ifname, 1);

	WBD_EXIT();
	return;
}

/* Enable STA roam and VAP follow. Mostly when the backhaul STA is disconnected we need to enable
 * roaming and set keep ap up to 0
 */
static void
wbd_blanket_util_enable_bh_sta_roam_and_vap_follow(i5_dm_interface_type *i5_ifr)
{
	char tmp[256];
	WBD_ENTER();

	WBD_INFO("Enable backhaul STA("MACF") roaming and up virtual APs up only if the backhaul "
		"STA is associated\n", ETHERP_TO_MACF(i5_ifr->InterfaceId));

	/* First enable back all the disabled networks from the previous attempts */
	snprintf(tmp, sizeof(tmp), "wpa_cli -i %s enable_network all", i5_ifr->ifname);
	WBD_INFO("%s\n", tmp);
	system(tmp);
	blanket_set_keep_ap_up(i5_ifr->ifname, 0); /* VAP Follow */
	if (WBD_IS_HAPD_ENABLED(wbd_get_ginfo()->flags)) {
		if (wbd_blanket_util_set_supplicant_ap_scan(i5_ifr, 1) == TRUE) {
			/* Perform scan only if the STA is not associated */
			if (!wbd_blanket_is_sta_associated(i5_ifr->ifname)) {
				snprintf(tmp, sizeof(tmp), "wpa_cli -i %s scan", i5_ifr->ifname);
				WBD_INFO("%s\n", tmp);
				system(tmp);
			}
		}
	}
	/* cfg80211_roam IOVAR - enable roaming */
	WBD_INFO("wl -i %s cfg80211_roam %d\n", i5_ifr->ifname,
		WBD_IS_HAPD_ENABLED(wbd_get_ginfo()->flags) ? 1 : 0);
	blanket_set_cfg80211_roam(i5_ifr->ifname,
		WBD_IS_HAPD_ENABLED(wbd_get_ginfo()->flags) ? 1 : 0);
	i5_ifr->roam_enabled = TRUE;

	/* Client CSA IOVAR - enable sending client_csa */
	WBD_INFO("wl -i %s client_csa 1\n", i5_ifr->ifname);
	blanket_set_client_csa(i5_ifr->ifname, 1);

	blanket_set_allow_bgdfs_on_apsta(i5_ifr->ifname, 0);

	WBD_EXIT();
	return;
}

/* We need to disable or enable the roaming. If the i5_ifr is provided and the operation is disable
 * the roaming, then disable in all the other STA interfaces except i5_ifr
 */
void
wbd_ieee1905_set_bh_sta_params(t_i5_bh_sta_cmd cmd, i5_dm_interface_type *i5_ifr)
{
	int ret = WBDE_OK;
	i5_dm_device_type *i5_self_device;
	i5_dm_interface_type *i5_iter_ifr;
	WBD_ENTER();

	/* If restart is started, do not process */
	if (WBD_CLOSING_APP(wbd_get_ginfo()->flags)) {
		WBD_INFO("Do not process as the restart/reboot started\n");
		goto end;
	}

	if ((cmd == IEEE1905_BH_STA_ROAM_ENAB_VAP_FOLLOW) &&
		(i5_iter_ifr = wbd_slave_is_other_bsta_associated(FALSE, TRUE, i5_ifr))) {
		WBD_INFO("Command for VAP to follow but STA["MACF"] is associated\n\n",
			ETHERP_TO_MACF(i5_iter_ifr->InterfaceId));
		goto end;
	}

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_self_device, &ret);

	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type,
		i5_self_device->interface_list) {
		if (!I5_IS_BSS_STA(i5_iter_ifr->mapFlags)) {
			continue;
		}

		switch (cmd) {
			case IEEE1905_BH_STA_ROAM_DISB_VAP_UP:
				if (i5_iter_ifr == i5_ifr) {
					break;
				}
				wbd_blanket_util_disable_bh_sta_roam_and_vap_up(i5_iter_ifr);
				break;
			case IEEE1905_BH_STA_ROAM_ENAB_VAP_FOLLOW:
				/* If MLO is enabled, enable BH STA roam for the connected
				 * affiliated STA link interface also. For non mlo case if the
				 * interface is provided, enable only on that interface.
				 * For main link additionally checks the assoc link bitmap
				 * to handle the pretend assoc scenario's.
				 */
				if (i5_ifr && I5_IS_IFR_MLO_ENAB(i5_ifr->flags) &&
					i5_ifr->link_id >= 0) {
					if (I5_IS_IFR_PART_OF_MLO_ASSOC(i5_ifr->assoc_link_bitmap,
						i5_iter_ifr->link_id) == TRUE) {
						WBD_INFO("ifr[%s/%s] link_id[%d/%d] peerMLD "
							"["MACDBG"/"MACDBG"] assoc link bitmap "
							"[0x%x/0x%x]are part of same "
							"bsta mld set roam enable on [%s]\n",
							i5_ifr->ifname, i5_iter_ifr->ifname,
							i5_ifr->link_id, i5_iter_ifr->link_id,
							MAC2STRDBG(i5_ifr->bsta_peer_mld),
							MAC2STRDBG(i5_iter_ifr->bsta_peer_mld),
							i5_ifr->assoc_link_bitmap,
							i5_iter_ifr->assoc_link_bitmap,
							i5_iter_ifr->ifname);
					} else {
						WBD_INFO("ifr[%s/%s] link_id[%d/%d] peerMLD "
							"["MACDBG"/"MACDBG"] skip roam enable on "
							"%s \n", i5_ifr->ifname,
							i5_iter_ifr->ifname, i5_ifr->link_id,
							i5_iter_ifr->link_id,
							MAC2STRDBG(i5_ifr->bsta_peer_mld),
							MAC2STRDBG(i5_iter_ifr->bsta_peer_mld),
							i5_iter_ifr->ifname);
						break;
					}
				} else if (i5_ifr && i5_iter_ifr != i5_ifr) {
					break;
				}
				wbd_blanket_util_enable_bh_sta_roam_and_vap_follow(i5_iter_ifr);
				break;
			default:
				WBD_ERROR("Unknown backhaul STA configuration cmd: %d\n", cmd);
				break;
		}
	}
end:
	WBD_EXIT();
}

/* Get the interface metric like channel utilization and noise ect.. */
int
wbd_blanket_get_interface_metric(char *ifname, ieee1905_interface_metric *metric)
{
	int ret = WBDE_OK, buflen = WBD_MAX_BUF_512;
	int busy = 0;
	char *data_buf = NULL;
	wl_chanim_stats_t *list;
	WBD_ENTER();

	data_buf = (char*)wbd_malloc(buflen, &ret);
	WBD_ASSERT_MSG("Ifname[%s] Failed to allocate memory for chanim_stats\n", ifname);
	ret = blanket_get_chanim_stats(ifname, WL_CHANIM_COUNT_ONE, data_buf, buflen);
	if (ret != WBDE_OK) {
		WBD_WARNING("Ifname[%s] Failed to get the chanim_stats. Err[%d]\n",
			ifname, ret);
		goto end;
	}

	list = (wl_chanim_stats_t*)data_buf;
	if (list->count <= 0) {
		WBD_WARNING("Ifname[%s] No chanim stats\n", ifname);
		goto end;
	}
	busy = list->stats[0].ccastats[1] + list->stats[0].ccastats[2] +
		list->stats[0].ccastats[3] + list->stats[0].ccastats[4] +
		list->stats[0].ccastats[7] + list->stats[0].ccastats[8];
	metric->chan_util = (unsigned char)((busy * 255) / 100);
	metric->noise = (unsigned char)(WBD_RSSI_TO_RCPI(list->stats[0].bgnoise));
	metric->transmit = (unsigned char)((list->stats[0].ccastats[0] * 255) / 100);
	metric->receive_self = (unsigned char)((list->stats[0].ccastats[1] * 255) / 100);
	metric->receive_other = (unsigned char)((list->stats[0].ccastats[2] * 255) / 100);
	WBD_DEBUG("Ifname[%s] Busy[%d] chan_util[%d] Noise[%d/%d] Transmit[%d/%d] "
		"ReceiveSelf[%d/%d] ReceiveOther[%d/%d]\n", ifname, busy, metric->chan_util,
		metric->noise, list->stats[0].bgnoise, metric->transmit, list->stats[0].ccastats[0],
		metric->receive_self, list->stats[0].ccastats[1], metric->receive_other,
		list->stats[0].ccastats[2]);

end:
	if (data_buf) {
		free(data_buf);
	}
	WBD_EXIT();
	return ret;
}

/* Get backhaul STA profile of the connected device from sta_info. The ifanme can be WDS ifname
 * in case of upstream AP or backhaul STA interface name
 */
unsigned char
wbd_blanket_get_bh_sta_profile(char *ifname)
{
	int ret = WBDE_OK;
	char wl_ifname[IFNAMSIZ] = {0};
	unsigned char profile = 0, mac[MAC_ADDR_LEN] = {0};
	sta_info_t sta_info;
	WBD_ENTER();

	/* If it's WDS interface, then get the MAC address of the backhaul STA connected to
	 * this backhaul AP
	 */
	if (!strncmp(ifname, "wds", strlen("wds"))) {
		wl_wlif_wds_ap_ifname(ifname, wl_ifname);

		blanket_get_bh_sta_mac_from_wds(wl_ifname, ifname, mac);
		WBD_DEBUG("ifname[%s] wlname[%s] MAC["MACDBG"]\n", ifname, wl_ifname,
			MAC2STRDBG(mac));

		/* Profile information is in map_flags of sta_info. Get it */
		ret = blanket_get_sta_info(wl_ifname, (struct ether_addr*)mac, &sta_info);
		WBD_ASSERT_MSG("%s: bSTA["MACF"] STA_INFO iovar failed. %s\n", wl_ifname,
			ETHERP_TO_MACF(mac), wbderrorstr(ret));
	} else {
		/* If it is backhaul STA then get the BSSID */
		blanket_get_bssid(ifname, (struct ether_addr*)mac);

		/* Profile information is in map_flags of sta_info. Get it */
		ret = blanket_get_sta_info(ifname, (struct ether_addr*)mac, &sta_info);
		WBD_ASSERT_MSG("%s: bSTA["MACF"] STA_INFO iovar failed. %s\n", ifname,
			ETHERP_TO_MACF(mac), wbderrorstr(ret));
	}

	if (sta_info.map_flags & WL_MAP_STA_PROFILE0) {
		WBD_INFO("ifname[%s] wlname[%s] MAC["MACDBG"] its profile0\n",
			ifname, wl_ifname, MAC2STRDBG(mac));
		profile = ieee1905_map_profile0;
	} else if (sta_info.map_flags & WL_MAP_STA_PROFILE1) {
		WBD_INFO("ifname[%s] wlname[%s] MAC["MACDBG"] its profile1\n",
			ifname, wl_ifname, MAC2STRDBG(mac));
		profile = ieee1905_map_profile1;
	} else if (sta_info.map_flags & WL_MAP_STA_PROFILE2) {
		WBD_INFO("ifname[%s] wlname[%s] MAC["MACDBG"] its profile2\n",
			ifname, wl_ifname, MAC2STRDBG(mac));
		profile = ieee1905_map_profile2;
	} else {
		WBD_INFO("ifname[%s] wlname[%s] MAC["MACDBG"] map_flags[%d]. Set it to current "
			"device profile\n",
			ifname, wl_ifname, MAC2STRDBG(mac), sta_info.map_flags);
		profile = wbd_get_ginfo()->map_profile;
	}

end:
	WBD_EXIT();
	return profile;
}

/* set or unset association disallowed attribute in beacon */
int
wbd_blanket_mbo_assoc_disallowed(char *ifname, unsigned char reason)
{
	int ret = WBDE_OK;
	WBD_ENTER();

	ret = blanket_mbo_assoc_disallowed(ifname, reason);
	WBD_ASSERT();

end:
	WBD_EXIT();
	return ret;
}

/* Set DFS channel clear, as indicated by the controller */
void
wbd_blanket_set_dfs_chan_clear(char *ifname, ieee1905_chan_pref_rc_map *chan_pref)
{
	chanspec_t chanspec;
	int i;
	uint bw = 0;
	int band;

	if (chan_pref->pref == 0 || chan_pref->reason != I5_REASON_CHAN_CLEAR_IND) {
		WBD_ERROR("Channel Prefernce[%d] or reason[%d] not valid\n",
			chan_pref->pref, chan_pref->reason);
		return;
	}

	band = blanket_opclass_to_band(chan_pref->regclass);
	if (band != WL_CHANSPEC_BAND_5G) {
		WBD_WARNING("[%s]: DFS channel are only in 5G band. Skip channel clear "
			"for regclass [%d] band [%d] # of channels [%d\n",
			ifname, chan_pref->regclass, band, chan_pref->count);
		return;
	}
	WBD_DEBUG("[%s]:Set DFS channel clear for regclass [%d] Number of channels [%d]\n",
		ifname, chan_pref->regclass, chan_pref->count);

	blanket_get_bw_from_rc(chan_pref->regclass, &bw);
	for (i = 0; i < chan_pref->count; i++) {
		chanspec = blanket_prepare_chanspec(chan_pref->channel[i],
			chan_pref->regclass, bw, band);
		WBD_DEBUG("Clearing for channel [%d] chanspec [0x%x]\n",
			chan_pref->channel[i], chanspec);
		blanket_set_chan_info(ifname, chanspec, 0);
	}
}

/* Update the mapflags of all the wireless interfaces */
int
wbd_slave_update_map_flags_of_all_ifr()
{
	int ret = WBDE_OK;
	i5_dm_device_type *i5_self_dev = NULL;
	i5_dm_interface_type *i5_iter_ifr = NULL;

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_self_dev, &ret);
	/* update the MAP Flags of all the wireless interfaces */
	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {

		/* Skip non wireless interfaces */
		if (!I5_IS_IFR_WIRELESS(i5_iter_ifr->flags)) {
			continue;
		}

		i5_iter_ifr->mapFlags = wbd_get_map_flags(i5_iter_ifr->prefix);
		WBD_INFO("ifname[%s] mapflags[%x]\n", i5_iter_ifr->ifname, i5_iter_ifr->mapFlags);
	}
end:
	return ret;
}

/* Check if any of the STA interface is connected to upstream AP */
i5_dm_interface_type*
wbd_slave_is_other_bsta_associated(bool update_map_flags,
		bool get_bssid, i5_dm_interface_type *i5_ifr)
{
	int ret = WBDE_OK;
	i5_dm_device_type *i5_self_dev = NULL;
	i5_dm_interface_type *i5_iter_ifr = NULL;
	struct ether_addr bssid;

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_self_dev, &ret);

	/* first update the MAP Flags of all the wireless interfaces if not updated. This is
	 * because, when we call this function before start messaging, these flags are not updated.
	 */
	if (update_map_flags) {
		wbd_slave_update_map_flags_of_all_ifr();
	}

	/* Go through each interface */
	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {
		/* Skit itself */
		if (i5_ifr == i5_iter_ifr) {
			continue;
		}

		/* Only for STA interface */
		if (!I5_IS_BSS_STA(i5_iter_ifr->mapFlags)) {
			continue;
		}

		/* Skip interface with the same peer bSTA MLD */
		if (i5_ifr && I5_IS_IFR_MLO_ENAB(i5_ifr->flags) && i5_ifr->link_id >= 0 &&
			!eacmp(i5_ifr->bsta_peer_mld, i5_iter_ifr->bsta_peer_mld)) {
			WBD_INFO("Skip [%s] with the same bSTA peer MLD "MACF"\n",
				i5_iter_ifr->ifname, ETHERP_TO_MACF(i5_iter_ifr->bsta_peer_mld));
			continue;

		}

		if (get_bssid) {
			/* If the BSSID is not NULL for a interface, then it is connected to
			 * upstrem AP
			 */
			if (blanket_get_bssid(i5_iter_ifr->ifname, (struct ether_addr*)&bssid)
				== WBDE_OK) {
				if (!(ETHER_ISNULLADDR((struct ether_addr*)&bssid))) {
					WBD_INFO("ifname[%s] is associated\n", i5_iter_ifr->ifname);
					return i5_iter_ifr;
				}
			}
		} else {
			if (!ETHER_ISNULLADDR(i5_iter_ifr->bssid)) {
				WBD_INFO("Yes %s is associated\n", i5_iter_ifr->ifname);
				return i5_iter_ifr;
			}
		}
	}

end:
	return NULL;
}

/* Set all backhaul STA DPP / Non-DPP credentials by extracting it from backhaul BSS.
 * This is helpful if the onboarding was over the Ethernet
 */
int
wbd_set_bh_sta_cred_from_bh_bss(wlif_bss_t *bss_in, ieee1905_client_bssinfo_type *bss)
{
	wlif_wps_nw_creds_t creds;
	wlif_dpp_creds_t dpp_creds;
	bool is_dpp = FALSE;

	if (!bss) {
		return -1;
	}
	is_dpp = (bss->AuthType & IEEE1905_AUTH_DPP);

	/* Set Non-DPP Credentials on Backhaul STA */
	if (!is_dpp) {
		/* Fill Non-DPP Credential Object */
		bzero(&creds, sizeof(creds));
		if (bss->ssid.SSID_len >= sizeof(creds.ssid) ||
			memcpy_s(creds.ssid, sizeof(creds.ssid), bss->ssid.SSID,
			bss->ssid.SSID_len) != 0) {
			WBD_ERROR("SSID copy failed: length %d leaves no room for null "
				"terminator in buffer size %zu\n",
				bss->ssid.SSID_len, sizeof(creds.ssid));
			return -1;
		}
		if (bss->NetworkKey.key_len >= sizeof(creds.nw_key) ||
			memcpy_s(creds.nw_key, sizeof(creds.nw_key), bss->NetworkKey.key,
			bss->NetworkKey.key_len) != 0) {
			WBD_ERROR("NetworkKey copy failed: length %d leaves no room for null "
				"terminator in buffer size %zu\n",
				bss->NetworkKey.key_len, sizeof(creds.nw_key));
			return -1;
		}

		if (bss->AuthType & IEEE1905_AUTH_WPAPSK) {
			if (add_to_list("psk", creds.akm_str, sizeof(creds.akm_str))) {
				WBD_ERROR("Failed to append psk to backhaul creds akm_str [%s] "
					"size[%zu] \n", creds.akm_str, sizeof(creds.akm_str));
				return -1;
			}
		}

		if (bss->AuthType & IEEE1905_AUTH_WPA2PSK) {
			if (add_to_list("psk2", creds.akm_str, sizeof(creds.akm_str))) {
				WBD_ERROR("Failed to append psk2 to backhaul creds akm_str [%s] "
					"size[%zu] \n", creds.akm_str, sizeof(creds.akm_str));
				return -1;
			}
		}

		if (bss->AuthType & IEEE1905_AUTH_SAE) {
			if (add_to_list("sae", creds.akm_str, sizeof(creds.akm_str))) {
				WBD_ERROR("Failed to append sae to backhaul creds akm_str [%s] "
					"size[%zu] \n", creds.akm_str, sizeof(creds.akm_str));
				return -1;
			}
		}

		if (bss->AuthType & IEEE1905_AUTH_SAE_EXT) {
			if (add_to_list("sae-ext", creds.akm_str, sizeof(creds.akm_str))) {
				WBD_ERROR("Failed to append sae-ext to backhaul creds akm_str [%s] "
					"size[%zu] \n", creds.akm_str, sizeof(creds.akm_str));
				return -1;
			}
		}

		ieee1905_1905EncrToCrypto(bss->EncryptType, creds.encr_str, sizeof(creds.encr_str));

		WBD_INFO("Set Backhaul STA Credentials : SSID[%s] AKM_STR[%s] "
			"BSS Values : AuthType[%x] EncryptType[%x] ENCR_STR[%s] Flags[%x] "
			"Closed[%d] Disabled[%d]\n",
			creds.ssid, creds.akm_str,
			bss->AuthType, bss->EncryptType, creds.encr_str, bss->flags, bss->Closed,
			bss->disabled);
	/* Set DPP Credentials on Backhaul STA */
	} else {
		/* Fill DPP Credential Object */
		bzero(&dpp_creds, sizeof(dpp_creds));
		if (bss->ssid.SSID_len >= sizeof(dpp_creds.ssid) ||
			memcpy_s(dpp_creds.ssid, sizeof(dpp_creds.ssid), bss->ssid.SSID,
			bss->ssid.SSID_len) != 0) {
			WBD_ERROR("SSID copy failed: length %d leaves no room for null "
				"terminator in buffer size %zu\n",
				bss->ssid.SSID_len, sizeof(dpp_creds.ssid));
			return -1;
		}
		dpp_creds.netrole = WBD_HS_DPP_NETROLE_BH_STA;
		(void)wbd_auth_to_akm_str(bss->AuthType, dpp_creds.akm, sizeof(dpp_creds.akm));
		if (bss->AuthType & IEEE1905_AUTH_PASS_REQ) {
			if (bss->NetworkKey.key_len >= sizeof(dpp_creds.dpp_psk) ||
				memcpy_s(dpp_creds.dpp_psk, sizeof(dpp_creds.dpp_psk), bss->NetworkKey.key,
				bss->NetworkKey.key_len) != 0) {
				WBD_ERROR("DPP PSK copy failed: length %d leaves no room for null "
					"terminator in buffer size %zu\n",
					bss->NetworkKey.key_len, sizeof(dpp_creds.dpp_psk));
				return -1;
			}
		}
		WBDSTRNCPY(dpp_creds.dpp_connector,
			blanket_nvram_prefix_safe_get(WBD_HS_MAP_BHSTA_PREFIX,
			NVRAM_DPP_CONNECTOR), sizeof(dpp_creds.dpp_connector));
		WBDSTRNCPY(dpp_creds.dpp_csign,
			blanket_nvram_prefix_safe_get(WBD_HS_MAP_BHSTA_PREFIX,
			NVRAM_DPP_CSIGN), sizeof(dpp_creds.dpp_csign));
		WBDSTRNCPY(dpp_creds.dpp_netaccess_key,
			blanket_nvram_prefix_safe_get(WBD_HS_MAP_BHSTA_PREFIX,
			NVRAM_DPP_NETACCESS_KEY), sizeof(dpp_creds.dpp_netaccess_key));
		WBDSTRNCPY(dpp_creds.dpp_pp_key,
			blanket_nvram_prefix_safe_get(WBD_HS_MAP_BHSTA_PREFIX,
			NVRAM_DPP_PP_KEY), sizeof(dpp_creds.dpp_pp_key));

		WBD_INFO("Set Backhaul STA DPP Credentials : "
			"SSID[%s] Netrole[%d] AKM_Str[%s] "
			"map_bhsta_dpp_connector[%s] map_bhsta_dpp_csign[%s] "
			"\t BSS Values : AuthType[%x] EncryptType[%x] Flags[%x] "
			"Closed[%d] Disabled[%d]\n",
			dpp_creds.ssid,
			dpp_creds.netrole, dpp_creds.akm,
			dpp_creds.dpp_connector, dpp_creds.dpp_csign,
			bss->AuthType, bss->EncryptType, bss->flags,
			bss->Closed, bss->disabled);
	}
	if (bss_in) {
		return wl_wlif_update_backhaul_sta_settings(bss_in,
			(is_dpp ? ((void *)&dpp_creds) : ((void *)&creds)), is_dpp);
	} else {
		return wl_wlif_map_configure_backhaul_sta_interface(NULL,
			(is_dpp ? ((void *)&dpp_creds) : ((void *)&creds)), is_dpp);
	}
}

/* Enable or Disable Low RSSI based roaming */
void
wbd_slave_set_bh_sta_roam_state(int state)
{
	int ret = WBDE_OK, roam_delta, rssi_thld;
	i5_dm_device_type *i5_self_dev = NULL;
	i5_dm_interface_type *i5_iter_ifr = NULL;
	char prefix[IFNAMSIZ], *nvram_val, tmp[NVRAM_MAX_PARAM_LEN];

	/* Only if the WPA supplicant is taking care of STA connection */
	if (!WBD_IS_HAPD_ENABLED(wbd_get_ginfo()->flags)) {
		goto end;
	}

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_self_dev, &ret);

	/* Go through each interface */
	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {

		/* Only for STA interface */
		if (!I5_IS_BSS_STA(i5_iter_ifr->mapFlags)) {
			continue;
		}

		/* Get Prefix from OS specific interface name */
		blanket_get_interface_prefix(i5_iter_ifr->ifname, prefix, sizeof(prefix));
		WBD_DEBUG("ifname %s prefix %s is backhaul STA and state to set is %d\n",
			i5_iter_ifr->ifname, prefix, state);

		/* state 1 means low RSSI roaming, set the roam trigger and roam delta also */
		if (state == 1) {
			/* Get the roam trigger RSSI threshold */
			rssi_thld = WBD_DEF_BH_STA_ROAM_TRIGGER;
			if ((nvram_val = nvram_get(strcat_r_s(prefix, NVRAM_ROAM_TRIGGER, tmp,
				sizeof(tmp))))) {
				rssi_thld = atoi(nvram_val);
			}
			WBD_INFO("ifname %s prefix %s is backhaul STA. roam.val %d\n",
				i5_iter_ifr->ifname, prefix, rssi_thld);

			/* zero means do not set roam trigger and do not enable roaming */
			if (rssi_thld >= 0) {
				continue;
			}

			/* Enable firmware roaming only for low RSSI(WLC_ROAM_STATE_LOW_RSSI) */
			WBD_INFO("wl -i %s cfg80211_roam %d\n", i5_iter_ifr->ifname, state);
			blanket_set_cfg80211_roam(i5_iter_ifr->ifname, state);

			/* Set roam trigger */
			blanket_set_roam_trigger(i5_iter_ifr->ifname, rssi_thld);

			/* Set roam delta if the NVRAM is defined */
			if ((nvram_val = nvram_get(strcat_r_s(prefix, NVRAM_ROAM_DELTA, tmp,
				sizeof(tmp))))) {
				roam_delta = atoi(nvram_val);
				blanket_set_roam_delta(i5_iter_ifr->ifname, roam_delta);
				WBD_INFO("ifname %s prefix %s is backhaul STA. "
					"set roam delta %d\n", i5_iter_ifr->ifname, prefix,
					roam_delta);
			}
		} else {
			/* Set firmware roaming state */
			WBD_INFO("wl -i %s cfg80211_roam %d\n", i5_iter_ifr->ifname, state);
			blanket_set_cfg80211_roam(i5_iter_ifr->ifname, state);
			WBD_INFO("ifname %s prefix %s is backhaul STA. Set roam state to %d\n",
				i5_iter_ifr->ifname, prefix, state);
		}
	}

end:
	return;
}

/* Disconnect all the backhaul STA interfaces except i5_ifr
 * also pass event interface to get assoc_link_bitmap
 */
void
wbd_slave_disconnect_all_bstas(i5_dm_interface_type *evt_ifr, i5_dm_interface_type *i5_ifr)
{
	int ret = WBDE_OK;
	i5_dm_device_type *i5_self_device;
	i5_dm_interface_type *i5_iter_ifr;
	struct ether_addr bssid;
	wbd_info_t *info = wbd_get_ginfo();
	uint8 assoc_link_bitmap;

	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_self_device, &ret);
	assoc_link_bitmap = evt_ifr ? evt_ifr->assoc_link_bitmap : i5_ifr->assoc_link_bitmap;

	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_device->interface_list) {
		if (!I5_IS_BSS_STA(i5_iter_ifr->mapFlags)) {
			continue;
		}
		/* Check MLO assoc happened on multiple links using the assoc_link_bitmap check */
		if ((i5_iter_ifr == i5_ifr) || (I5_IS_IFR_BSTA_MLO_ENAB(i5_iter_ifr->flags) &&
			assoc_link_bitmap && (I5_IFR_IS_MAIN_LINK(i5_iter_ifr) ||
			 I5_IS_IFR_PART_OF_MLO_ASSOC(assoc_link_bitmap, i5_iter_ifr->link_id)))) {
			wbd_blanket_util_set_supplicant_ap_scan(i5_iter_ifr, 1);
			continue;
		}

		/* While radio is coming out of power down state, check if it is associated
		 * to same mld than skip disconnecting.
		 */
		if (isbitset(i5_self_device->power_down_radio_bitmap, i5_iter_ifr->unit) &&
			!eacmp(i5_ifr->bsta_peer_mld, i5_iter_ifr->bsta_peer_mld)) {
			WBD_INFO("Ifr[%s] is in power_down state and associated to mld["MACF"]."
				"Skip disconnecting\n", i5_iter_ifr->ifname,
				ETHERP_TO_MACF(i5_iter_ifr->bsta_peer_mld));
			continue;
		}

		blanket_set_keep_ap_up(i5_iter_ifr->ifname, 1); /* VAP UP */

		/* If hostapd is enabled, roaming in firmware is disabled
		 * from wlconf. Actual raoming will be handled by
		 * wpa_supplicant. So here raoming in wpa_supplicant
		 * should be disabled
		 */
		wbd_blanket_util_set_supplicant_ap_scan(i5_iter_ifr, 0);
		i5_iter_ifr->roam_enabled = FALSE;

		/* Only in case of non MLO perform Deauth if associated */
		if (!I5_IS_IFR_BSTA_MLO_ENAB(i5_iter_ifr->flags) ||
			ETHER_ISNULLADDR(i5_iter_ifr->bsta_peer_mld)) {
			bzero(&bssid, sizeof(bssid));
			if ((blanket_get_bssid(i5_iter_ifr->ifname, &bssid) != WBDE_OK) ||
				(ETHER_ISNULLADDR(&bssid))) {
				WBD_INFO("ifname[%s] is not associated\n", i5_iter_ifr->ifname);
			} else {
				WBD_INFO("ifname : %s Disconnect backhaul STA ["MACF"] from BSSID "
					"["MACF"]\n", i5_iter_ifr->ifname,
					ETHERP_TO_MACF(i5_iter_ifr->InterfaceId),
					ETHER_TO_MACF(bssid));
				blanket_deauth_sta(i5_iter_ifr->ifname, &bssid,
					DOT11_RC_DEAUTH_LEAVING);
			}
		}

		/* MCHAN enbaled restart ACSD interface not part of BSTA to get channel stats
		 * CSP:CS00012237941
		 */
		/* Multi Channel mode is enabled on interface restart acsd */
		if (WBD_MCHAN_ENAB_ON_BAND(info->mchan_band, i5_iter_ifr->band)) {
			blanket_nvram_prefix_set(i5_iter_ifr->prefix, NVRAM_FORCE_ACSD, "1");

			ret = wbd_slave_restart_acsd(i5_iter_ifr);
		}
	}
end:
	WBD_EXIT();
}

/* Update BSSID's of all the backhaul STAs. Return 1 if any of the BSTA associated */
int
wbd_blanket_util_update_bssids_of_all_bstas(i5_dm_device_type *i5_self_dev)
{
	int ret = 0;
	i5_dm_interface_type *i5_iter_ifr = NULL;
	WBD_ENTER();

	/* Go through each interface */
	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {

		/* Only for STA interface */
		if (!I5_IS_BSS_STA(i5_iter_ifr->mapFlags)) {
			continue;
		}

		/* Get the BSSID */
		if (blanket_get_bssid(i5_iter_ifr->ifname, (struct ether_addr*)&i5_iter_ifr->bssid)
			== WBDE_OK) {
			if (!ETHER_ISNULLADDR(i5_iter_ifr->bssid)) {
				WBD_INFO("%s is associated to ["MACF"]\n", i5_iter_ifr->ifname,
					ETHERP_TO_MACF(i5_iter_ifr->bssid));
				ret = 1;

				blanket_get_peer_mld_mac(i5_iter_ifr->ifname,
					(struct ether_addr*)i5_iter_ifr->bssid,
					(struct ether_addr*)i5_iter_ifr->bsta_peer_mld);
				WBD_INFO("%s Peer MLD MAC ["MACF"]\n", i5_iter_ifr->ifname,
					ETHERP_TO_MACF(i5_iter_ifr->bsta_peer_mld));
			}
		}
	}

	WBD_EXIT();
	return ret;
}

/* Disable roaming and keep the AP up on all the disconnected BSTAs */
void
wbd_blanket_util_vap_up_on_disconnected_bstas(i5_dm_device_type *i5_self_dev)
{
	i5_dm_interface_type *i5_iter_ifr = NULL;
	WBD_ENTER();

	/* Go through each interface */
	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {

		/* Only for STA interface */
		if (!I5_IS_BSS_STA(i5_iter_ifr->mapFlags)) {
			continue;
		}

		/* If the BSSID not NULL, that means it is connected. So skip */
		if (!ETHER_ISNULLADDR(i5_iter_ifr->bssid)) {
			continue;
		}

		wbd_blanket_util_disable_bh_sta_roam_and_vap_up(i5_iter_ifr);
	}

	WBD_EXIT();
	return;
}

/* Set keep_ap_up on all BSTAs */
void
wbd_blanket_util_set_bsta_keep_ap_up(i5_dm_device_type *i5_self_dev, int keep_ap_up)
{
	i5_dm_interface_type *i5_iter_ifr = NULL;
	WBD_ENTER();

	/* Go through each interface */
	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {

		/* Only for STA interface */
		if (!I5_IS_BSS_STA(i5_iter_ifr->mapFlags)) {
			continue;
		}

		blanket_set_keep_ap_up(i5_iter_ifr->ifname, keep_ap_up);
	}

	WBD_EXIT();
	return;
}

/* Enable/Disable CCE advertisement in beacons and probe responses on all the fronthaul BSS in this
 * device
 */
void
wbd_blanket_dpp_cce_indication(int enable)
{
	i5_dm_device_type *i5_device = i5DmGetSelfDevice();
	i5_dm_interface_type *i5_iter_ifr;
	i5_dm_bss_type *i5_iter_bss;
	char cmd[WBD_MAX_BUF_256] = {0};
	WBD_ENTER();

	if (!WBD_IS_BKT_SLV_DPP_ONBOARDED(wbd_get_ginfo()->wbd_slave->flags)) {
		WBD_DEBUG("Not onboarded using DPP\n");
		return;
	}

	WBD_INFO("Received DPP CCE Indication Message to %s CCE IE in Beacon and Probe Responses\n",
		(enable ? "Enable" : "Disable"));

	/* Loop for all the Interfaces in Device */
	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_device->interface_list) {

		/* Loop for all the BSSs in Interface */
		foreach_i5glist_item(i5_iter_bss, i5_dm_bss_type, i5_iter_ifr->bss_list) {

			/* Only for Fronthaul BSS */
			if (!I5_IS_BSS_FRONTHAUL(i5_iter_bss->mapFlags)) {
				continue;
			}

			/* Command for dpp_configurator_connectivity set */
			bzero(cmd, sizeof(cmd));
			snprintf(cmd, sizeof(cmd),
				"hostapd_cli -i %s set dpp_configurator_connectivity %d",
				i5_iter_bss->ifname, enable);
			WBD_INFO("%s\n", cmd);
			system(cmd);
		}
	}

	WBD_EXIT();
}

/* Start/Stop DPP Chirping Procedure on this Interface */
static void
wbd_blanket_util_dpp_start_stop_chirp(char *wpas_prefix, char *ifname, bool start,
	int own, int iter)
{
	char cmd[WBD_MAX_SUP_CMD_LEN];
	WBD_ENTER();

	if (start) {
		snprintf(cmd, sizeof(cmd), "wpa_cli -i %s dpp_chirp own=%d iter=%d",
			ifname, own, iter);
	} else {
		snprintf(cmd, sizeof(cmd), "wpa_cli -i %s dpp_stop_chirp", ifname);
	}

	WBD_INFO("%s DPP Chirping Procedure for bSTA on [%s]: %s\n",
		start ? "Started" : "Stopped", ifname, cmd);
	system(cmd);

	WBD_EXIT();
}

/* Check if the DPP chirp is still in progress. If it is in progress we should delay the chirp
 * or else supplicant will stop the old chirp and start from fresh. This will prevent chirping on
 * all the channels if there are more number of RootAPs advertising CCE on different channel
 */
static bool
wbd_blanket_is_dpp_chirping(char *wpas_prefix, char *ifname)
{
	bool is_chirping = FALSE;
	char cmd[WBD_MAX_SUP_CMD_LEN];
	FILE *fp = NULL;
	char result[256] = {0x0};
	WBD_ENTER();

	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s dpp_is_chirping", ifname);
	WBD_INFO("%s\n", cmd);

	fp = popen(cmd, "r");
	if (!fp) {
		WBD_ERROR("Failed to execute command %s\n", cmd);
		goto end;
	}

	if (fgets(result, sizeof(result), fp) != NULL) {
		if (atoi(result)) {
			is_chirping = TRUE;
		}
	} else {
		WBD_ERROR("%s: No result from supplicant\n", ifname);
	}

	pclose(fp);

end:
	WBD_INFO("%s: %s chirping\n", ifname, (is_chirping ? "" : "Not"));
	WBD_EXIT();
	return is_chirping;
}

/* Start/Stop DPP Chirping Procedure on all bSTAs */
int
wbd_blanket_util_dpp_start_stop_chirp_on_bstas(bool start)
{
	int ret = WBDE_INV_ARG;
	i5_dm_interface_type *i5_iter_ifr = NULL;
	i5_dm_device_type *i5_self_dev = NULL;
	int own = 0, iter = 0;
	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_self_dev, &ret);

	iter = blanket_get_config_val_int(NULL, NVRAM_MAP_DPP_ONBOOT_CHIRP_COUNT,
		DEF_MAP_DPP_ONBOOT_CHIRP_COUNT);
	if (iter <= 0) {
		WBD_WARNING("Invalid chirp count [%d]\n", iter);
		goto end;
	}

	/* Find all the interface matching the rfband_list */
	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {

		/* Only for bSTA interfaces */
		if (!I5_IS_BSS_STA(i5_iter_ifr->mapFlags)) {
			continue;
		}

		/* Start the chirp only from Main MLO interface if MLO is enabled */
		if (I5_IS_IFR_BSTA_MLO_ENAB(i5_iter_ifr->flags) &&
			!I5_IFR_IS_MAIN_LINK(i5_iter_ifr)) {
			continue;
		}

		/* If the chirp is already in progress, postpone the chirp */
		if (wbd_blanket_is_dpp_chirping(i5_iter_ifr->prefix, i5_iter_ifr->ifname)) {
			WBD_WARNING("Previous DPP chirping is already in progress on %s interface "
				"and we are skipping the chirp\n", i5_iter_ifr->ifname);
			ret = WBDE_OK;
			goto end;
		}

		/* Fetch bSTA interface's Current Bootstrapping Info ID  */
		own = blanket_get_config_val_int(i5_iter_ifr->prefix,
			NVRAM_MAP_DPP_ENR_CURR_BS_ID, DEF_MAP_DPP_ENR_CURR_BS_ID);

		/* Start/Stop DPP Chirping Procedure on this bSTA Interface */
		wbd_blanket_util_dpp_start_stop_chirp(i5_iter_ifr->prefix,
			i5_iter_ifr->ifname, start, own, iter);
		ret = WBDE_OK;
	}

end:
	WBD_EXIT();
	return ret;
}

/* DPP reconfiguration on this Interface */
static void
wbd_blanket_util_start_dpp_reconfig(char *wpas_prefix, char *ifname, int iter)
{
	char cmd[WBD_MAX_SUP_CMD_LEN];
	WBD_ENTER();

	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s dpp_reconfig %d iter=%d",
		ifname, iter, (iter ? iter : 1));

	WBD_INFO("Started DPP Reconfiguration Procedure for bSTA on [%s]: %s\n", ifname, cmd);
	system(cmd);

	WBD_EXIT();
}

/* Start DPP Reconfiguration on all bSTAs */
int
wbd_blanket_util_start_dpp_reconfig_on_bstas()
{
	int ret = WBDE_INV_ARG;
	i5_dm_interface_type *i5_iter_ifr = NULL;
	i5_dm_device_type *i5_self_dev = NULL;
	int iter = 0;
	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_self_dev, &ret);

	iter = blanket_get_config_val_int(NULL, NVRAM_MAP_DPP_ONBOOT_CHIRP_COUNT,
		DEF_MAP_DPP_ONBOOT_CHIRP_COUNT);
	if (iter <= 0) {
		WBD_WARNING("Invalid chirp count [%d]\n", iter);
		goto end;
	}

	/* Find all the interface matching the rfband_list */
	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {

		/* Only for bSTA interfaces */
		if (!I5_IS_BSS_STA(i5_iter_ifr->mapFlags)) {
			continue;
		}

		/* Start DPP reconfiguration on this bSTA Interface */
		wbd_blanket_util_start_dpp_reconfig(i5_iter_ifr->prefix,
			i5_iter_ifr->ifname, iter);
		ret = WBDE_OK;
	}

end:
	WBD_EXIT();
	return ret;
}

/* Trigger backhaul STA association to the tbss using wpa_supplicant cli cmds */
void
wbd_blanket_do_backhaul_sta_steer(char *prefix, char *ifname,
	ieee1905_backhaul_steer_msg *bh_steer_req, bool is_ifr_changed,
	i5_dm_interface_type *i5_ifr_main, unsigned char *real_link_bssid)
{
	int band;
	char cmd[WBD_MAX_BUF_128] = {0};
	uint start_factor, frequency;
	int first_network_id = -1;
	int ret;
	/* bh_steer_req->trgt_bssid is the AP MLD address for MLO steering, not a
	 * literal over-the-air BSSID. real_link_bssid, when available, is the real
	 * BSSID of the specific link to scan for and connect to.
	 */
	unsigned char *scan_bssid = real_link_bssid ? real_link_bssid : bh_steer_req->trgt_bssid;

	band = blanket_opclass_to_band(bh_steer_req->opclass);

	/* Get the first network block IDs dynamically
	 * If retrieval fails, fall back to default value 0
	 */
	ret = wl_wlif_wpa_supp_get_network_ids(ifname, &first_network_id, NULL);
	if (ret < 0 || first_network_id < 0) {
		/* Restore defaults if retrieval failed or no network found */
		first_network_id = 0;
		WBD_WARNING("Failed to get network ID for %s (ret=%d, first_id=%d) "
			"using default: 0\n", ifname, ret, first_network_id);
	} else {
		WBD_INFO("Retrieved network ID for %s: first=%d\n", ifname, first_network_id);
	}

	/* Set the target BSSID for the first network */
	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s set_network %d bssid "MACDBG"", ifname,
		first_network_id, MAC2STRDBG(scan_bssid));
	WBD_INFO("%s\n", cmd);
	system(cmd);

	snprintf(cmd, sizeof(cmd), "wpa_cli -i %s save_config", ifname);
	WBD_INFO("%s\n", cmd);
	system(cmd);

	/* Enable AP scan irrespective of status */
	if (i5_ifr_main) {
		snprintf(cmd, sizeof(cmd), "wpa_cli -i %s ap_scan 1", i5_ifr_main->ifname);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	} else {
		snprintf(cmd, sizeof(cmd), "wpa_cli -i %s ap_scan 1", ifname);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	if (is_ifr_changed) {
		if (i5_ifr_main) {
			snprintf(cmd, sizeof(cmd), "wpa_cli -i %s scan bssid="MACDBG"",
				i5_ifr_main->ifname, MAC2STRDBG(scan_bssid));
		} else {
			snprintf(cmd, sizeof(cmd), "wpa_cli -i %s scan bssid="MACDBG"", ifname,
				MAC2STRDBG(scan_bssid));
		}
	} else {
		/* For scan on particular channel, for wpa supplicant we should pass frequency.
		 * For getting the frequency we should pass control channela and start_factor.
		 * start_factor depends on band. So get the band and from band get start_factor
		 */
		if (band == WL_CHANSPEC_BAND_5G) {
			start_factor = WF_CHAN_FACTOR_5_G;
		} else if (band == WL_CHANSPEC_BAND_2G) {
			start_factor = WF_CHAN_FACTOR_2_4_G;
		} else {
			start_factor = WF_CHAN_FACTOR_6_G;
		}
		frequency = wf_channel2mhz(bh_steer_req->channel, start_factor);

		if (i5_ifr_main) {
			snprintf(cmd, sizeof(cmd), "wpa_cli -i %s scan "
				"freq=%u bssid="MACDBG"", i5_ifr_main->ifname, frequency,
				MAC2STRDBG(scan_bssid));
		} else {
			snprintf(cmd, sizeof(cmd), "wpa_cli -i %s scan "
				"freq=%u bssid="MACDBG"", ifname,
				frequency, MAC2STRDBG(scan_bssid));
		}
	}
	WBD_INFO("%s\n", cmd);
	system(cmd);
}

int
wbd_slave_get_mlo_config()
{
	int ret = WBDE_OK;
	i5_dm_device_type *i5_self_dev = NULL;
	i5_dm_interface_type *i5_iter_ifr = NULL;
	uint8 mlo_links = 0;
#ifdef MULTIAP_PLUGFEST
	uint8 nvval_mlo_links;
#endif /* MULTIAP_PLUGFEST */
	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_self_dev, &ret);

	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {
		int mlo_enable = 0, link_id = -1, mld_unit;

		/* Skip non wireless interfaces */
		if (!I5_IS_IFR_WIRELESS(i5_iter_ifr->flags)) {
			continue;
		}

		ret = blanket_iovar_getint(i5_iter_ifr->ifname, "mlo_enable", &mlo_enable);
		if (mlo_enable == 1) {
			i5_iter_ifr->flags |= I5_FLAG_IFR_MLO_ENAB;
			i5_self_dev->dev_flags |= I5_DEV_FLAG_MLO;
			mlo_links++;

			if (blanket_iovar_getint(i5_iter_ifr->ifname, "mlo_unit", &link_id) == 0) {
				i5_iter_ifr->link_id = (int8)link_id;
			}

			if (I5_IS_BSS_STA(i5_iter_ifr->mapFlags)) {
				if ((blanket_iovar_getint(i5_iter_ifr->ifname, "mld_unit",
					&mld_unit) == 0) && (mld_unit != 0xff)) {
					i5_iter_ifr->flags |= I5_FLAG_IFR_BSTA_MLO_ENAB;
				} else {
					WBD_INFO("%s: bSTA MLO Disabled(0x%x)\n",
						i5_iter_ifr->ifname, mld_unit);
				}
			}
		}

		WBD_INFO("ifname[%s] MLO enable[%d] link_id %d\n", i5_iter_ifr->ifname,
			I5_IS_IFR_MLO_ENAB(i5_iter_ifr->flags), link_id);
	}

	if (mlo_links) {
#ifdef MULTIAP_PLUGFEST
		/* For plugfest as a testbed device needs to support single link. So, if the
		 * NVRAM is defined override number of links supported
		 */
		nvval_mlo_links = blanket_get_config_val_uint(NULL,
			WBD_NVRAM_MAP_CERT_MLO_MAX_LINKS, 255);
		if (nvval_mlo_links != 255) {
			WBD_ERROR("EasyMesh CERT : Overriding AP/bSTA Max links from %u to %u\n",
				mlo_links, nvval_mlo_links);
			mlo_links = nvval_mlo_links;
		}
#endif /* MULTIAP_PLUGFEST */
		if (mlo_links > MLO_MAX_LINKS) {
			mlo_links = MLO_MAX_LINKS;
		}
		i5_self_dev->WiFi7AgentCaps.MaxNumMLDs = MLO_MAX_MLDS;
		i5_self_dev->WiFi7AgentCaps.MaxLinks = (mlo_links - 1) |
			((mlo_links - 1) << IEEE1905_WiFi7_AP_MAX_LINKS_SHIFT);
		i5_self_dev->WiFi7AgentCaps.Caps = IEEE1905_WiFi7_TIDMAP_TIDTOANYLINK;
	}
	WBD_INFO("MLOMaxMLDs [%d] MaxAPLinks [%d] MaxLinks[0x%x] Caps [0x%x]\n",
		i5_self_dev->WiFi7AgentCaps.MaxNumMLDs, mlo_links,
		i5_self_dev->WiFi7AgentCaps.MaxLinks, i5_self_dev->WiFi7AgentCaps.Caps);
end:
	WBD_EXIT();
	return ret;
}

/* Get affiliated AP metrics for a BSS. This should get metrics only from Client MLDs */
int
wbd_blanket_util_get_affiliated_ap_metrics(i5_dm_bss_type *i5_bss)
{
	int ret = WBDE_OK;
	i5_dm_network_topology_type *i5_topology;
	i5_dm_device_type *i5_self_device = i5DmGetSelfDevice();
	i5_dm_bss_type *i5_main_bss;
	i5_dm_clients_type *i5_sta = NULL;
	i5_sta_mld_affiliated_sta_conf_t *affiliated_sta, *bss_affiliated_sta = NULL;
	ieee1905_affiliated_ap_metric affiliated_metric;
	sta_info_t sta_info;
	ieee1905_mlo_sta_link_stats link_stats[MLO_MAX_LINKS];
	ieee1905_affiliated_sta_metric *aff_sta_metric;
	uint8 link_id;
	i5_glbl_clients_t *glbl_client;
	WBD_ENTER();

	bzero(&affiliated_metric, sizeof(affiliated_metric));

	i5_topology = ieee1905_get_datamodel();

	foreach_iglist_item(glbl_client, i5_glbl_clients_t, i5_topology->g_clients) {

		bss_affiliated_sta = NULL;

		i5_sta = glbl_client->pdmclient;
		if (!I5_CLIENT_IS_ANY_MLO(i5_sta)) {
			/* This STA is not MLO */
			continue;
		}

		if (I5_DEV_FROM_CLIENT(i5_sta) != i5_self_device) {
			continue;
		}

		i5_main_bss = I5_BSS_FROM_CLIENT(i5_sta);
		if (i5_main_bss->mld_unit != i5_bss->mld_unit) {
			continue;
		}

		/* mlo scb_stats is supported for MLO client */
		if (I5_CLIENT_IS_MLO(i5_sta)) {
			char *mlo_stats_ifname = i5DmGetMLOStatsIfnameForClient(i5_sta);

			if (mlo_stats_ifname == NULL) {
				WBD_ERROR("Failed to get MLO stats ifname for STA MAC["MACF"]\n",
					ETHERP_TO_MACF(i5_sta->mac));
				continue;
			}

			bzero(&link_stats, sizeof(link_stats));
			ret = blanket_get_mlo_link_stats(mlo_stats_ifname,
				(struct ether_addr *)i5_sta->mac, link_stats, MLO_MAX_LINKS);
			WBD_ASSERT();
		}

		/* Update affiliated STA link stats */
		foreach_iglist_item(affiliated_sta, i5_sta_mld_affiliated_sta_conf_t,
			i5_sta->mld_conf->affiliated_stas) {
			if (I5_CLIENT_IS_MLO(i5_sta)) {
				aff_sta_metric = &affiliated_sta->affiliated_metric;
				link_id = affiliated_sta->link_id;
				aff_sta_metric->packets_sent = link_stats[link_id].tx_pkts;
				aff_sta_metric->packets_recv = link_stats[link_id].rx_pkts;
				aff_sta_metric->tx_packet_err = link_stats[link_id].tx_failures;
				aff_sta_metric->tx_pkts_total = link_stats[link_id].tx_pkts_total;
				aff_sta_metric->tx_rate = ((link_stats[link_id].tx_rspec == -1) ? 0 :
					link_stats[link_id].tx_rspec) / 1000;
				aff_sta_metric->rx_rate = ((link_stats[link_id].rx_rspec == -1) ? 0 :
					link_stats[link_id].rx_rspec) / 1000;
				aff_sta_metric->packets_recv_mcast = link_stats[link_id].rx_mcast_pkts;
				aff_sta_metric->bytes_recv = link_stats[link_id].rx_bytes;
				aff_sta_metric->mcast_bytes_recv = link_stats[link_id].rx_mcast_bytes;
			}

			if (!eacmp(affiliated_sta->bssid, i5_bss->BSSID)) {
				bss_affiliated_sta = affiliated_sta;
				WBD_INFO("Affiliated STA ["MACF"] is assocted to ["MACF"]\n",
					ETHERP_TO_MACF(affiliated_sta->sta_mac), ETHERP_TO_MACF(i5_bss->BSSID));
			}
		}

		if (bss_affiliated_sta == NULL) {
			/* Affiliated STA not associated to this BSS */
			continue;
		}

		/* get STA_INFO */
		ret = blanket_get_sta_info(i5_bss->ifname,
			(struct ether_addr*)bss_affiliated_sta->sta_mac, &sta_info);
		if (ret != WBDE_OK) {
			WBD_WARNING("%s: Failed to get STA["MACF"] info\n",
				i5_bss->ifname, ETHERP_TO_MACF(bss_affiliated_sta->sta_mac));
			continue;
		}

		/* Update pseudo MLO affiliated STA link stats */
		if (I5_CLIENT_IS_PSEUDO_MLO(i5_sta)) {
			foreach_iglist_item(affiliated_sta, i5_sta_mld_affiliated_sta_conf_t,
					i5_sta->mld_conf->affiliated_stas) {
				aff_sta_metric = &affiliated_sta->affiliated_metric;
				aff_sta_metric->packets_sent = (unsigned int)dtoh32(sta_info.tx_pkts);
				aff_sta_metric->packets_recv = (unsigned int)dtoh32(sta_info.rx_ucast_pkts);
				aff_sta_metric->tx_packet_err = (unsigned int)dtoh32(sta_info.tx_failures);
				aff_sta_metric->tx_pkts_total = (unsigned int)dtoh32(sta_info.tx_tot_pkts);
				aff_sta_metric->tx_rate = (unsigned int)(dtoh32(sta_info.tx_rate) / 1000);
				aff_sta_metric->rx_rate = (unsigned int)(dtoh32(sta_info.rx_rate) / 1000);
				aff_sta_metric->packets_recv_mcast = (uint64)dtoh64(sta_info.rx_mcast_pkts);
				aff_sta_metric->bytes_recv = (uint64)dtoh64(sta_info.rx_ucast_bytes);
				aff_sta_metric->mcast_bytes_recv = (uint64)dtoh64(sta_info.rx_mcast_bytes);
			}
		}

		aff_sta_metric = &bss_affiliated_sta->affiliated_metric;

		affiliated_metric.packetsSent += (uint64)aff_sta_metric->tx_pkts_total;
		affiliated_metric.packetsReceived += (uint64)(aff_sta_metric->packets_recv +
			aff_sta_metric->packets_recv_mcast);
		affiliated_metric.packetSentErrors += (uint64)aff_sta_metric->tx_packet_err;
		affiliated_metric.unicastBytesSent += (uint64)sta_info.tx_ucast_bytes;
		affiliated_metric.unicastBytesReceived += (uint64)aff_sta_metric->bytes_recv;
		affiliated_metric.multicastBytesSent += (uint64)sta_info.tx_mcast_bytes;
		affiliated_metric.multicastBytesReceived +=
			(uint64)aff_sta_metric->mcast_bytes_recv;
		/* TODO: Broadcast details not there in sta_info yet. So not filling
		 * broadcastBytesSent and broadcastBytesReceived
		 */

		WBD_DEBUG("%s: Metrics for STA MAC["MACF"] and BSSID["MACF"] tx_tot_pkts[%u] "
			"rx_tot_pkts[%u] tx_failures[%u] tx_ucast_bytes[%llu] "
			"rx_ucast_bytes[%llu] tx_mcast_bytes[%llu] rx_mcast_bytes[%llu]\n",
			i5_bss->ifname, ETHERP_TO_MACF(bss_affiliated_sta->sta_mac),
			ETHERP_TO_MACF(i5_bss->BSSID), sta_info.tx_tot_pkts,
			sta_info.rx_tot_pkts, sta_info.tx_failures,
			sta_info.tx_ucast_bytes, sta_info.rx_ucast_bytes,
			sta_info.tx_mcast_bytes, sta_info.rx_mcast_bytes);
	}

	memcpy(&i5_bss->APMetric.affiliated_metric, &affiliated_metric,
		sizeof(i5_bss->APMetric.affiliated_metric));

	WBD_INFO("Ifname[%s] BSSID["MACF"] packetsSent[%llu] packetsReceived[%llu] "
		"packetSentErrors[%llu] unicastBytesSent[%llu] unicastBytesReceived[%llu] "
		"multicastBytesSent[%llu] multicastBytesReceived[%llu] broadcastBytesSent[%llu] "
		"broadcastBytesReceived[%llu]\n",
		i5_bss->ifname, ETHERP_TO_MACF(i5_bss->BSSID), affiliated_metric.packetsSent,
		affiliated_metric.packetsReceived, affiliated_metric.packetSentErrors,
		affiliated_metric.unicastBytesSent, affiliated_metric.unicastBytesReceived,
		affiliated_metric.multicastBytesSent, affiliated_metric.multicastBytesReceived,
		affiliated_metric.broadcastBytesSent, affiliated_metric.broadcastBytesReceived);

end:
	WBD_EXIT();
	return ret;
}

/* Cretae the SSIDs for a VLANID and create traffic separation policy from NVRAM */
static int
wbd_load_ts_vlanid(ieee1905_config *config, unsigned short vlanid)
{
	char nvname[128], name[256], *nvval, *next = NULL;
	ieee1905_ts_policy_t *ts_policy = NULL;
	ieee1905_ssid_type ssid;
	WBD_ENTER();

	WBD_INFO("Load VLAN config for VLAN ID %d\n", vlanid);

	/* Add VLAN ID to policy list. this return the pointer to the policy if added
	 * successfully or if the VLAN ID is already present in the list
	 */
	ts_policy = i5DmAddVLANIDToList(&config->ts_policy_list, vlanid);
	if (ts_policy == NULL) {
		WBD_WARNING("Failed to add VLAN ID[%d] to list\n", vlanid);
		goto end;
	}

	/* Get SSIDs for the corresponding VLAN ID and create list for SSIDs */
	snprintf(nvname, sizeof(nvname), "map_ts_%d_ssid", vlanid);
	nvval = blanket_nvram_safe_get(nvname);
	if (strlen(nvval) <= 0) {
		WBD_WARNING("NVRAM[%s] Not Defined. SSID list not present for VLAN ID[%d]\n",
			nvname, vlanid);
		goto end;
	}

	/* For each SSID in the NVRAM list */
	foreach(name, nvval, next) {

		/* Un-escape spaces in SSID */
		wbd_unescape_space(name);

		bzero(&ssid, sizeof(ssid));
		ssid.SSID_len = (unsigned char)strlen(name);
		WBDSTRNCPY((char*)ssid.SSID, name, sizeof(ssid.SSID));

		/* Add SSID to the VLAN policy list */
		WBD_INFO("VLAN ID[%d] SSID[%s] Len[%d]. Add SSID to list\n\n", vlanid, ssid.SSID,
			ssid.SSID_len);
		if (i5DmAddSSIDToList(&config->ts_policy_list, &ts_policy->ssid_list,
			&ssid) == NULL) {
			WBD_WARNING("For VLAN ID[%d] Failed to add SSID[%s] of len[%d] to list\n",
				vlanid, ssid.SSID, ssid.SSID_len);
			goto end;
		}
	}

	WBD_DEBUG("Load VLAN config for VLAN ID %d is successfull\n", vlanid);
	WBD_EXIT();
	return 0;

end:
	if (ts_policy) {
		i5DmGlistCleanup(&ts_policy->ssid_list);
		ieee1905_glist_delete(&config->ts_policy_list, (dll_t*)ts_policy);
		free(ts_policy);
	}
	WBD_EXIT();

	return -1;
}
/* Fill the VLAN policy structure for MultiAP R2 */
static int
wbd_slave_fill_vlan_policy(ieee1905_config *config, uint16 sec_vlan_id)
{
	int ret = -1;
	unsigned short vlan_id;
	char name[256], *nvval, *next = NULL;
	WBD_ENTER();

	/* Get VLAN ID list from NVRAM */
	nvval = blanket_nvram_safe_get(NVRAM_MAP_TS_VLANS);
	if (strlen(nvval) <= 0) {
		WBD_INFO("NVRAM[%s] Not set. So, traffic separation policy is not present\n",
			NVRAM_MAP_TS_VLANS);
		goto end;
	}

	/* For each VLAN ID in the NVRAM list */
	foreach(name, nvval, next) {
		vlan_id = (unsigned short)strtoul(name, NULL, 0);
		if (wbd_load_ts_vlanid(config, vlan_id) == -1) {
			goto end;
		}
	}

	ret = WBDE_OK;
	config->flags |= I5_INIT_FLAG_TS_ACTIVE;

end:
	WBD_EXIT();
	return ret;
}

/* Read the VLAN(Traffic separation) configuration */
void
wbd_slave_read_vlan_config(ieee1905_config *config)
{
	int ret = -1;
	uint16 sec_vlan_id;
	WBD_ENTER();

	bzero(config, sizeof(*config));

	ieee1905_glist_init(&config->ts_policy_list);

	wbd_get_basic_common_vlan_config(config, &sec_vlan_id);

	if (config->flags & I5_INIT_FLAG_TS_SUPPORTED) {
		ret = wbd_slave_fill_vlan_policy(config, sec_vlan_id);
	}

	if (ret != WBDE_OK) {
		i5DmTSPolicyCleanup(&config->ts_policy_list);
		WBD_INFO("Failed to load traffic separation policy either due to guest is not "
			"enabled or failed to read the data\n");
	}

	WBD_EXIT();
}

/* Monitor the assoclist in BSS */
static int
wbd_blanket_util_monitor_bss_assoclist(char *ifname, struct ether_addr *bssid, struct maclist* list,
	i5_dm_bss_type *i5_frcd_inact_main_alt_bss)
{
	int ret, iter_sta, sta_added = 0;
	i5_dm_device_type *i5_device = i5DmGetSelfDevice();
	i5_dm_clients_type *i5_sta = NULL;
	WBD_ENTER();

	/* get assoc sta list */
	ret = blanket_get_assoclist(ifname, list, WLC_IOCTL_MAXLEN);
	if (ret != WBDE_OK) {
		goto end;
	}

	for (iter_sta = 0; iter_sta < list->count; iter_sta++) {

		i5_sta = i5DmFindClientInDevice(i5_device, (unsigned char*)&list->ea[iter_sta],
			NULL);
		if (i5_sta) {
			i5_sta->flags |= I5_CLIENT_FLAG_QUERY_STATE;
		} else {
			WBD_INFO("STA["MACF"] not found\n", ETHERP_TO_MACF(&list->ea[iter_sta]));
			if (blanket_add_sta_checking_stainfo_flags(ifname, bssid,
				&list->ea[iter_sta], TRUE, i5_frcd_inact_main_alt_bss, NULL) == 0) {
				sta_added = 1;
			}
		}
	}

end:
	/* 'struct maclist' can contain 1 or more maclists, thus the allocation exceeds the size of
	 * the actual struct. coverity understands the standard flexible array member format, but
	 * not the old style (ea[1])
	 */
	/* coverity[suspicious_sizeof] */
	bzero(list, WLC_IOCTL_MAXLEN);
	WBD_EXIT();
	return sta_added;
}

/* Monitor the assoclist in interface */
static int
wbd_blanket_util_monitor_ifr_assoclist(i5_dm_interface_type *i5_ifr, struct maclist* list)
{
	int sta_added = 0;
	i5_dm_bss_type *i5_bss;
	WBD_ENTER();

	/* Traverse BSS List */
	foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr->bss_list) {

		if (wbd_blanket_util_monitor_bss_assoclist(i5_bss->ifname,
			(struct ether_addr*)i5_bss->BSSID, list, NULL) == 1) {
			sta_added = 1;
		}
	}

	WBD_EXIT();
	return sta_added;
}

/* Monitor the assoclist. If the client is present in firmware assoclist but not in datamodel,
 * add it. If the client is not present in firmware but present in datamodel, remove it
 */
void
wbd_blanket_util_monitor_assoclist()
{
	int sta_removed, sta_added = 0;
	i5_dm_network_topology_type *i5_topology = ieee1905_get_datamodel();
	i5_dm_device_type *i5_device = i5DmGetSelfDevice();
	i5_dm_interface_type *i5_iter_ifr, *i5_ifr_main = NULL;
	struct maclist* list = NULL;
	i5_frcd_inact_main_t *frcd_inact_main;
	i5_dm_bss_type *i5_frcd_inact_main_alt_bss; /* Alternate BSS for the forced inactive main */
	WBD_ENTER();

	list = (struct maclist*)wbd_malloc(WLC_IOCTL_MAXLEN, NULL);
	if (!list) {
		goto end;
	}

	/* Mark all the clients as pending */
	i5DmClientPending(i5_device);

	/* First check assoclist from all the BSS on MAIN interface */
	i5_ifr_main = i5DmFindMainMLOLinkInterfaceInDevice(i5_device);
	if (i5_ifr_main) {
		if (wbd_blanket_util_monitor_ifr_assoclist(i5_ifr_main, list) == 1) {
			sta_added = 1;
		}
	}

	/* Next from forced inactive list */
	foreach_iglist_item(frcd_inact_main, i5_frcd_inact_main_t, i5_topology->frcd_inact_main) {
		if (frcd_inact_main->alt_bss) {
			i5_frcd_inact_main_alt_bss = frcd_inact_main->alt_bss;
		} else {
			i5_frcd_inact_main_alt_bss = i5DmFindMatchingBSSForForcedInactiveMain(
				i5_device, frcd_inact_main->mld_unit);
			frcd_inact_main->alt_bss = i5_frcd_inact_main_alt_bss;
		}

		if (i5_frcd_inact_main_alt_bss) {
			if (wbd_blanket_util_monitor_bss_assoclist(frcd_inact_main->ifname,
				(struct ether_addr *)i5_frcd_inact_main_alt_bss->BSSID, list,
				i5_frcd_inact_main_alt_bss) == 1) {
				sta_added = 1;
			}
		} else {
			WBD_WARNING("%s: Alternate bss not found for mld unit %d\n",
				frcd_inact_main->ifname, frcd_inact_main->mld_unit);
		}
	}

	/* Next from non main BSS */
	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_device->interface_list) {

		if (i5_iter_ifr == i5_ifr_main) {
			continue;
		}

		if (wbd_blanket_util_monitor_ifr_assoclist(i5_iter_ifr, list) == 1) {
			sta_added = 1;
		}
	}

	/* Remove all the clients which are still in pending state */
	sta_removed = i5DmClientDone(i5_device);
	if (sta_removed || sta_added) {
		WBD_INFO("STAs in datamodel changed, send Topology Notification. STA added %d "
			"sta removed %d\n", sta_added, sta_removed);
		i5MessageTopologyNotificationSend(NULL, NULL, 0);
	}

end:
	if (list) {
		free(list);
	}
	WBD_EXIT();
}

/* Run the hostapd or wpa_supplicant command and get the output */
int
wbd_blanket_util_run_hapd_wpasupp_cmd(char *cmd, char *output, size_t output_sz)
{
	int ret = -1;
	FILE *fp = NULL;
	WBD_ENTER();

	fp = popen(cmd, "r");
	if (!fp) {
		WBD_ERROR("Failed to execute command %s\n", cmd);
		goto end;
	}

	if (fgets(output, output_sz, fp) != NULL) {
		ret = WBDE_OK;
	} else {
		WBD_ERROR("%s: No result\n", cmd);
	}

	pclose(fp);

end:
	WBD_INFO("%s ret %d output %s\n", cmd, ret, output);
	WBD_EXIT();
	return ret;
}

/* Helper to build hostapd control socket path for a specific link ID */
static inline void
wbd_blanket_util_build_hapd_link_path(const char *ifname, int link_id,
	char *buf, size_t len)
{
	snprintf(buf, len, WBD_HAPD_LINK_PATH_PREFIX_FMT "%d",
		WBD_HAPD_SUPP_CTRL_DIR, ifname, link_id);
}

/* Helper to parse link ID from a hostapd control socket path */
static int
wbd_blanket_util_parse_hapd_link_id(const char *ifname, const char *path)
{
	char prefix[WBD_MAX_BUF_256];
	size_t prefix_len;
	int ret_id = WBD_HAPD_CTRL_LINKID_INVALID;

	WBD_ENTER();

	snprintf(prefix, sizeof(prefix), WBD_HAPD_LINK_PATH_PREFIX_FMT,
		WBD_HAPD_SUPP_CTRL_DIR, ifname);
	prefix_len = strlen(prefix);

	if (strncmp(path, prefix, prefix_len) == 0) {
		char *endptr;
		const char *link_str = path + prefix_len;

		if (*link_str != '\0') {
			long parsed_id = strtol(link_str, &endptr, 10);
			if (*endptr == '\0' && parsed_id >= 0 && parsed_id < MAX_MLO_LINKS) {
				ret_id = (int)parsed_id;
			}
		}
	}

	WBD_EXIT();
	return ret_id;
}

/* Get hostapd control interface path for a given BSS. With MLO support the control interface
 * will be like /var/run/hostapd/<ifname>_link<link_id>
 * Returns: WBDE_OK on success, error code on failure
 */
static int
wbd_blanket_util_get_hostapd_ctrl_path(i5_dm_bss_type *i5_bss, char *ctrl_path, size_t path_size)
{
	wbd_info_t *info = wbd_get_ginfo();
	i5_dm_interface_type *i5_ifr;
	wbd_bss_item_t *bss_vndr_data = NULL;
	int ret = WBDE_OK;

	WBD_ENTER();

	if (!i5_bss || !ctrl_path || path_size == 0) {
		WBD_ERROR("Invalid arguments for hostapd control path\n");
		ret = WBDE_INV_ARG;
		goto end;
	}

	if (i5_bss->vndr_data) {
		bss_vndr_data = (wbd_bss_item_t *)i5_bss->vndr_data;
	}

	/* Calculate hostapd control interface path based on MLO configuration */
	if (WBD_BSS_USES_HAPD_LINK_PATH(info, i5_bss)) {
		i5_ifr = I5_IFR_FROM_BSS(i5_bss);

		if (bss_vndr_data &&
			bss_vndr_data->hapd_ctrl_path_linkid != WBD_HAPD_CTRL_LINKID_INVALID) {
			/* Use cached link ID */
			wbd_blanket_util_build_hapd_link_path(i5_bss->ifname,
				bss_vndr_data->hapd_ctrl_path_linkid, ctrl_path, path_size);
		} else {
			int link_id_guess;

			/* Guess link ID: i5_ifr->link_id for MLO, 0 for pseudo MLO */
			if (I5_BSS_IS_MLO_ENAB(i5_bss)) {
				link_id_guess = i5_ifr->link_id;
			} else {
				link_id_guess = WBD_HAPD_PSEUDO_MLO_DFLT_LINKID;
			}

			wbd_blanket_util_build_hapd_link_path(i5_bss->ifname,
				link_id_guess, ctrl_path, path_size);
		}
	} else {
		snprintf(ctrl_path, path_size, "%s/hostapd/%s",
			WBD_HAPD_SUPP_CTRL_DIR, i5_bss->ifname);
	}

	WBD_DEBUG("Hostapd control path for %s: %s, ret %d (%s)\n",
		i5_bss->ifname, ctrl_path, ret, wbderrorstr(ret));

end:
	WBD_EXIT();

	return ret;
}

/* Wrapper to wbd_create_wpa_hapd_control_handle with self-healing for MLO link IDs */
int
wbd_blanket_util_create_wpa_hapd_control_handle(wbd_info_t *info, wbd_hapd_ctrl_t *hapd_ctrl,
	bcm_usched_fdscbfn *cbfn, i5_dm_bss_type *i5_bss)
{
	int ret = WBDE_OK;
	wbd_bss_item_t *bss_vndr_data = NULL;
	int cached_link_id = WBD_HAPD_CTRL_LINKID_INVALID;
	int is_hapd_mlo = 0;

	WBD_ENTER();

	if (!info || !hapd_ctrl || !i5_bss) {
		WBD_ERROR("Invalid arguments\n");
		ret = WBDE_INV_ARG;
		goto end;
	}

	ret = wbd_blanket_util_get_hostapd_ctrl_path(i5_bss, hapd_ctrl->wpa_ctrl_dir,
		sizeof(hapd_ctrl->wpa_ctrl_dir));
	if (ret != WBDE_OK) {
		goto end;
	}

	if (i5_bss->vndr_data) {
		bss_vndr_data = (wbd_bss_item_t *)i5_bss->vndr_data;
		cached_link_id = bss_vndr_data->hapd_ctrl_path_linkid;
	}

	if (WBD_BSS_USES_HAPD_LINK_PATH(info, i5_bss)) {
		is_hapd_mlo = 1;
	}

	/* Try the path provided by wbd_blanket_util_get_hostapd_ctrl_path (cached or guessed) */
	ret = wbd_create_wpa_hapd_control_handle(info, hapd_ctrl, cbfn);

	/* If it failed, and it's MLO on 2.12+, we can try to find the correct link ID */
	if (ret != WBDE_OK && is_hapd_mlo) {
		glob_t glob_result = {0};
		char pattern[WBD_MAX_BUF_256];
		char orig_path[sizeof(hapd_ctrl->wpa_ctrl_dir)];

		/* Save original path to skip it and restore on failure */
		snprintf(orig_path, sizeof(orig_path), "%s", hapd_ctrl->wpa_ctrl_dir);

		if (cached_link_id != WBD_HAPD_CTRL_LINKID_INVALID) {
			WBD_INFO("Failed to open hostapd control for %s using cached link ID %d, "
				"retrying...\n", i5_bss->ifname, cached_link_id);
			/* Cache might be stale, invalidate */
			bss_vndr_data->hapd_ctrl_path_linkid = WBD_HAPD_CTRL_LINKID_INVALID;
		}

		/* Path not found or stale, parse directory with glob */
		snprintf(pattern, sizeof(pattern),
			WBD_HAPD_LINK_PATH_PREFIX_FMT "*",
			WBD_HAPD_SUPP_CTRL_DIR, i5_bss->ifname);

		if (glob(pattern, 0, NULL, &glob_result) == 0) {
			size_t i;
			for (i = 0; i < glob_result.gl_pathc; i++) {
				int parsed_id = wbd_blanket_util_parse_hapd_link_id(i5_bss->ifname,
					glob_result.gl_pathv[i]);

				if (parsed_id != WBD_HAPD_CTRL_LINKID_INVALID) {
					/* Skip the path we already tried */
					if (strncmp(orig_path, glob_result.gl_pathv[i],
							sizeof(orig_path)) == 0) {
						continue;
					}

					/* Hostapds stale sockets are cleaned up on
					 * restart, and true multi-link BSSs are split into virtual
					 * interfaces before this point. Therefore, any socket that
					 * successfully opens here is guaranteed to be the active,
					 * correct socket for this ifname.
					 */
					snprintf(hapd_ctrl->wpa_ctrl_dir,
						sizeof(hapd_ctrl->wpa_ctrl_dir),
						"%s", glob_result.gl_pathv[i]);
					ret = wbd_create_wpa_hapd_control_handle(info, hapd_ctrl,
						cbfn);
					if (ret == WBDE_OK) {
						break;
					}
				}
			}
		}
		/* Unconditionally free glob_result to avoid memory leaks
		 * on partial matches
		 */
		globfree(&glob_result);

		if (ret != WBDE_OK) {
			/* Restore original path on total failure */
			snprintf(hapd_ctrl->wpa_ctrl_dir, sizeof(hapd_ctrl->wpa_ctrl_dir),
				"%s", orig_path);
		}
	}

	if (ret == WBDE_OK && bss_vndr_data &&
		bss_vndr_data->hapd_ctrl_path_linkid == WBD_HAPD_CTRL_LINKID_INVALID &&
		is_hapd_mlo) {
		int parsed_id = wbd_blanket_util_parse_hapd_link_id(i5_bss->ifname,
			hapd_ctrl->wpa_ctrl_dir);
		if (parsed_id != WBD_HAPD_CTRL_LINKID_INVALID) {
			bss_vndr_data->hapd_ctrl_path_linkid = (int8)parsed_id;
		}
	}

end:
	WBD_EXIT();
	return ret;
}

/* Send a SET command to hostapd via control interface
 * Returns: WBDE_OK on success, error code on failure
 */
int
wbd_blanket_util_hostapd_set_param(i5_dm_bss_type *i5_bss, const char *param_name,
	const char *param_value)
{
	wbd_hapd_ctrl_t hapd_ctrl;
	wbd_info_t *info = wbd_get_ginfo();
	char cmd[WBD_MAX_BUF_512] = {0};
	int ret;

	if (!i5_bss || !param_name || !param_value) {
		WBD_ERROR("Invalid arguments for hostapd control command\n");
		return WBDE_INV_ARG;
	}

	/* Initialize control structure */
	bzero(&hapd_ctrl, sizeof(hapd_ctrl));
	hapd_ctrl.wpa_ctrl_fd = -1;

	/* Open control interface */
	ret = wbd_blanket_util_create_wpa_hapd_control_handle(info, &hapd_ctrl, NULL,
		i5_bss);
	if (ret != WBDE_OK) {
		WBD_ERROR("Cannot open hostapd control for %s %s update\n",
			i5_bss->ifname, param_name);
		return ret;
	}

	/* Send SET command */
	snprintf(cmd, sizeof(cmd), "SET %s %s", param_name, param_value);
	WBD_INFO("Setting %s=%s via control interface: %s\n",
		param_name, param_value, i5_bss->ifname);

	ret = wbd_hapd_ctrl_send_command(&hapd_ctrl, cmd);
	if (ret != WBDE_OK) {
		WBD_ERROR("Failed to set %s for %s\n", param_name, i5_bss->ifname);
	} else {
		WBD_DEBUG("Successfully set %s for %s\n", param_name, i5_bss->ifname);
	}

	/* Cleanup control interface */
	wbd_info_cleanup_hapd_wpa_ctrl(info, &hapd_ctrl);
	return ret;
}
