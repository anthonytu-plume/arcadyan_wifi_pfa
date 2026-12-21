/*
 * WBD Weak Client identification Policy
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
 * $Id: wbd_slave_control.c 618311 2016-02-10 15:06:06Z $
 */

#define TYPEDEF_FLOAT_T
#include <math.h>
#include <dirent.h>

#include <bcmparams.h>
#include <wlutils.h>
#include "wbd_slave_control.h"
#include "wbd_json_utility.h"
#include "wbd_slave_com_hdlr.h"
#include "wbd_sock_utility.h"
#include "wbd_wl_utility.h"
#include "wbd_rc_shared.h"
#ifdef BCM_APPEVENTD
#include "wbd_appeventd.h"
#endif /* BCM_APPEVENTD */
#include "wbd_tlv.h"
#include "wbd_blanket_utility.h"
#include <wlif_utils.h>
#include "wbd_slave_vndr_brcm.h"
#include "ieee1905_utils.h"
#include "ieee1905_wlcfg.h"

/* Use a possible max data rate to filter bogus phyrate reading */
#define WBD_BK_MAX_DATA_RATE  6934
#define WBD_BK_MIN_PHYRATE	6
#define WBD_TXPWRBCKOF_DEF	6
#define WBD_OLPC_THRESH_DEF	10

/* mld reconfig operation type */
typedef enum {
	NONE = 0,
	ADD_LINK = 1,
	DEL_LINK = 2
} wbd_mld_reconfig_op_type_t;

/* Information for txpwr request timer callback */
typedef struct wbd_txpwr_arg {
	char ifname[IFNAMSIZ];	/* interface on which sta is associated */
	int txpwr;
} wbd_txpwr_arg_t;

/* Callback to set txpwr */
static void
wbd_slave_set_txpwr_cb(bcm_usched_handle *hdl, void *arg);
/* Remove the bakchual STA weak client watch dog timer */
static void wbd_slave_remove_backhaul_sta_weak_client_watchdog_timer(wbd_info_t *info);

extern void RAND_bytes(unsigned char *buf, int num);

/* Create the timer to retry the STEER again */
extern int wbd_slave_create_steer_retry_timer(wbd_slave_item_t *slave, i5_dm_clients_type *sta,
	wbd_slave_steer_resp_cb_data_t *resp_cb_data);

/* Write WPS configuration to hapd.conf file. If file pointer provided is NULL set it using CLI */
static void wbd_slave_update_hapd_wps_config(i5_dm_bss_type *i5_bss, FILE *fp);

/* Write DPP configuration to hapd.conf file. If file pointer provided is NULL set it using CLI */
static void wbd_slave_update_hapd_dpp_config(i5_dm_bss_type *i5_bss, FILE *fp, char *prefix);

/* Set multi_ap bss type as BH, FH or BH/FH */
static void wbd_slave_set_map_bss_type(char *ifname, unsigned char mapFlags, FILE *fp);

/* Set dpp_controller config on first fronthaul */
static void wbd_slave_update_dpp_controller_config(i5_dm_bss_type *i5_bss, FILE *fp);

/* Helper function to covert akm to wpa in hostapd.conf file */
static int wbd_slave_conv_akm_to_wpa(char *vif_prefix, int akm);

/* Write FBT configuration to hapd.conf file. If file pointer provided is NULL set it using CLI */
static void wbd_slave_update_hapd_fbt_config(char* ifname, FILE *fp);

/* Append the line "<param>=<in_val>/<def_val>" to the given file */
static void wbd_slave_fill_param_to_config_file(FILE *fp, char *param,
	char *in_val, char *def_val);

/* Helper function to set bss mld_unit */
static int wbd_slave_set_bss_mldunit(char* ifname, int mld_unit);

/* Helper function to add new forced inactive main to hostpad */
static int wbd_slave_add_new_forcedinactmain_to_hostapd(i5_dm_interface_type *i5_ifr,
	char *ctrl_ifname, uint8 *mld_nlinks);

/* Helper function to add new bss to hostpad */
static void wbd_slave_add_new_bss_to_hostapd_for_bss(char *ifname, i5_dm_bss_type *i5_bss,
	char *ctrl_ifname, uint8 *mld_nlinks);

/* Issue Multi-AP iovar to firmware for the BSS */
static void wbd_slave_apply_map_iovars_on_bss(i5_dm_bss_type *i5_bss);

/* Update ssid advertisement for the bss.
 * Returns 1 if changed, 0 if not changed.
 */
static int wbd_slave_update_ssid_advertisement(char *ifname, char *prefix, int value);

/* Issue hostapd cli command to change mld_unit for the BSS */
static void wbd_slave_update_hapd_mldunit(i5_dm_bss_type *i5_bss);

/* Apply FBT iovars */
void wbd_slave_apply_fbt_iovars_per_bss(i5_dm_bss_type *i5_bss);

/* Update akm when fbt per BSS is enabled */
void wbd_slave_update_akm_with_fbt_per_bss(i5_dm_bss_type *i5_bss);

/* Passes the association control request to the ieee1905 */
void
wbd_slave_send_assoc_control(int blk_time, unsigned char *source_bssid,
	unsigned char *trgt_bssid, struct ether_addr *sta_mac)
{
	ieee1905_client_assoc_cntrl_info assoc_cntrl;
	WBD_ENTER();

	/* Block only if the time period is provided */
	if (blk_time <= 0) {
		goto end;
	}

	/* send the client association control messages */
	bzero(&assoc_cntrl, sizeof(assoc_cntrl));
	eacopy(source_bssid, assoc_cntrl.source_bssid);
	eacopy(trgt_bssid, assoc_cntrl.trgt_bssid);
	assoc_cntrl.unblock = I5_CLIENT_ASSOC_CTRL_BLOCK; /* Means block */
	assoc_cntrl.time_period = blk_time;
	eacopy(sta_mac, assoc_cntrl.sta_mac);

	ieee1905_send_client_association_control(&assoc_cntrl);

end:
	WBD_EXIT();
}

/* Do legacy steering */
static void
wbd_do_legacy_sta_steer(wbd_slave_item_t *slave, ieee1905_steer_req *steer_req,
	ieee1905_sta_list *sta_info, ieee1905_bss_list *bss_info)
{
	int blk_time = slave->parent->parent->max.tm_blk_sta;
	struct ether_addr sta_mac;
	WBD_ENTER();

	eacopy(sta_info->mac, &sta_mac);

	wbd_slave_send_assoc_control(blk_time, steer_req->source_bssid, bss_info->bssid, &sta_mac);

	/* Block only if the time period is provided */
	if (blk_time > 0) {
		/* Block the STA on source BSSID */
		wl_wlif_block_mac(slave->wlif_hdl, sta_mac, blk_time);
	}

	/* Deauth the STA from current BSS */
	blanket_deauth_sta(slave->wbd_ifr.ifr.ifr_name, &sta_mac, DOT11_RC_DEAUTH_LEAVING);

	WBD_EXIT();
}

/* Send Steer Response Report message */
static void
wbd_slave_send_steer_resp_report_cmd(unsigned char *neighbor_al_mac,
	wbd_cmd_steer_resp_rpt_t *steer_resp_rpt)
{
	int ret = WBDE_OK;
	ieee1905_vendor_data vndr_msg_data;

	WBD_ENTER();
	/* Fill vndr_msg_data struct object to send Vendor Message */
	bzero(&vndr_msg_data, sizeof(vndr_msg_data));
	eacopy(neighbor_al_mac, vndr_msg_data.neighbor_al_mac);

	/* Allocate Dynamic mem for Vendor data from App */
	vndr_msg_data.vendorSpec_msg =
		(unsigned char *)wbd_malloc(IEEE1905_MAX_VNDR_DATA_BUF, &ret);
	WBD_ASSERT();

	WBD_INFO("Send Steer Response Report from Device["MACDBG"] to Device["MACDBG"]\n",
		MAC2STRDBG(ieee1905_get_al_mac()), MAC2STRDBG(vndr_msg_data.neighbor_al_mac));

	/* Encode Vendor Specific TLV for Message : Steer Response Report to send */
	ret = wbd_tlv_encode_steer_resp_report(steer_resp_rpt, vndr_msg_data.vendorSpec_msg,
		&vndr_msg_data.vendorSpec_len);
	WBD_ASSERT_MSG("Failed to encode Steer Response Report which needs to be sent "
		"from Device["MACDBG"] to Device["MACDBG"]\n",
		MAC2STRDBG(ieee1905_get_al_mac()), MAC2STRDBG(vndr_msg_data.neighbor_al_mac));

	/* Send Vendor Specific Message : Steer Response report */
	ret = wbd_slave_send_brcm_vndr_msg(&vndr_msg_data);
	WBD_CHECK_ERR_MSG(WBDE_DS_1905_ERR, "Failed to send "
		"Steer Response Report from Device["MACDBG"] to Device["MACDBG"], Error : %s\n",
		MAC2STRDBG(ieee1905_get_al_mac()), MAC2STRDBG(vndr_msg_data.neighbor_al_mac),
		wbderrorstr(ret));
end:
	if (vndr_msg_data.vendorSpec_msg) {
		free(vndr_msg_data.vendorSpec_msg);
	}

	WBD_EXIT();
}

/* Function to process the bss-trans response from steering library. */
static int
wbd_slave_process_bss_trans_resp_cb(char *ifname, void *data, int steer_resp,
	wl_wlif_bss_trans_resp_t *resp)
{
	int ret = WBDE_OK;
	uint8 free_cb_data = 1;
	wbd_slave_steer_resp_cb_data_t *resp_cb_data = (wbd_slave_steer_resp_cb_data_t*)data;
	wbd_slave_item_t *slave;
	wl_wlif_bss_trans_data_t *ioctl_data;
	i5_dm_clients_type *sta = NULL;
	i5_dm_bss_type *i5_bss;
	wbd_assoc_sta_item_t *assoc_sta = NULL;
	ieee1905_btm_report btm_report;

	/* Unset BTM report flag. This indicates that BTM report is recieved for WBD's BTM request
	 * and BTM report will be sent from here. Or else if the BTM report is received for
	 * others BTM request, we will send the unsolicited BTM report
	 */
	wbd_get_ginfo()->wbd_slave->flags &= ~WBD_BKT_SLV_FLAGS_BTM_REPORT_RECV;

	if (!resp_cb_data || !resp) {
		WBD_WARNING("For Ifname[%s] Invalid argument\n", ifname);
		goto end;
	}

	ioctl_data = (wl_wlif_bss_trans_data_t*)&resp_cb_data->ioctl_data;

	slave = wbd_ds_find_slave_ifname_in_blanket_slave(wbd_get_ginfo()->wbd_slave,
		ifname, &ret);
	if (!slave) {
		WBD_WARNING("For Ifname[%s] slave not found\n", ifname);
		goto end;
	}

	WBD_SAFE_GET_I5_SELF_BSS((unsigned char*)&slave->wbd_ifr.bssid, i5_bss, &ret);

	WBD_INFO("Band[%d] In BSS "MACF" Steer response from STA "MACF" resp=%d valid=%d status=%d"
		" BSSID "MACF"\n", slave->band, ETHER_TO_MACF(slave->wbd_ifr.bssid),
		ETHER_TO_MACF(ioctl_data->addr), steer_resp, resp->response_valid,
		resp->status, ETHER_TO_MACF(resp->trgt_bssid));

	/* Search for STA only if we need create steer retry timer. NOTE: no need of STA in
	 * assoclist to send the BTM response to controller
	 */
	if (slave->parent->parent->steer_retry_config.retry_count != 0) {
		sta = wbd_ds_find_sta_in_bss_assoclist(i5_bss, &ioctl_data->addr, &ret, &assoc_sta);
	}

	/* Update steer fail count */
	if (assoc_sta) {
		if (steer_resp == WLIFU_BSS_TRANS_RESP_ACCEPT) {
			assoc_sta->steer_fail_count = 0;
		} else {
			assoc_sta->steer_fail_count++;

			/* If steer response is not accept and steer retry is required
			 * create the timer to retry the STEER process
			 */
			if (slave->parent->parent->steer_retry_config.retry_count != 0) {
				/* Create Timer for retrying the steer */
				if (wbd_slave_create_steer_retry_timer(slave, sta, resp_cb_data) ==
					WBDE_OK) {
					free_cb_data = 0;
				}
			}
		}
	}

#ifdef BCM_APPEVENTD
	/* Send steer response to appeventd */
	wbd_appeventd_steer_resp(APP_E_WBD_SLAVE_STEER_RESP, slave->wbd_ifr.ifr.ifr_name,
		&ioctl_data->addr, steer_resp);
#endif /* BCM_APPEVENTD */

	/* If the response is valid and its Mandate steer send BTM report to controller */
	if (!(resp_cb_data->flags & WBD_STEER_RESP_CB_FLAGS_RETRY) &&
		IEEE1905_IS_STEER_MANDATE(resp_cb_data->request_flags)) {
		if (resp->response_valid) {
			bzero(&btm_report, sizeof(btm_report));

			eacopy(&resp_cb_data->req_al_mac, &btm_report.neighbor_al_mac);
			btm_report.request_flags = resp_cb_data->request_flags;
			eacopy(&i5_bss->BSSID, &btm_report.source_bssid);
			eacopy(&ioctl_data->addr, &btm_report.sta_mac);
			btm_report.status = resp->status;
			eacopy(&resp->trgt_bssid, &btm_report.trgt_bssid);
			btm_report.pDeviceController = i5DmFindController();
			ieee1905_send_btm_report(&btm_report);
		} else {
			wbd_cmd_steer_resp_rpt_t steer_resp_rpt;
			bzero(&steer_resp_rpt, sizeof(steer_resp_rpt));
			eacopy(&i5_bss->BSSID, &steer_resp_rpt.bssid);
			eacopy(&ioctl_data->addr, &steer_resp_rpt.sta_mac);
			wbd_slave_send_steer_resp_report_cmd(
				(unsigned char*)&resp_cb_data->req_al_mac, &steer_resp_rpt);
		}
	}

end:
	if (free_cb_data && resp_cb_data) {
		free(resp_cb_data);
		resp_cb_data = NULL;
	}
	return 0;
}

/* Fills all the tbss device links as wnm btq neighbors with mlie included */
static void
wbd_slave_fill_wnm_btq_nbrs(i5_dm_bss_type *i5_tbss, wl_wlif_wnm_btq_nbr_list_t *out_nbr_list)
{
	i5_dm_device_type *i5_tbss_device;
	i5_dm_interface_type *i5_ifr, *i5_parent_ifr;
	i5_dm_bss_type *i5_bss;
	wbd_bss_item_t *bss_vndr_data = NULL;
	nbr_rpt_elem_t *btq_nbr;
	uint16 tmp_val;
	uint32 bssid_info;
	uint8 phytype;

	i5_parent_ifr = (i5_dm_interface_type*)WBD_I5LL_PARENT(i5_tbss);
	i5_tbss_device = (i5_dm_device_type*)WBD_I5LL_PARENT(i5_parent_ifr);

	foreach_i5glist_item(i5_ifr, i5_dm_interface_type, i5_tbss_device->interface_list) {
		foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr->bss_list) {
			if (eacmp(i5_bss->mld_addr, i5_tbss->mld_addr) != 0) {
				continue;
			}

			if (out_nbr_list->count >= MAX_MLO_LINKS) {
				break;
			}

			bss_vndr_data = (wbd_bss_item_t*)i5_bss->vndr_data;
			bssid_info = bss_vndr_data ? bss_vndr_data->bssid_info : 0;
			phytype = bss_vndr_data ? bss_vndr_data->phytype : 0;

			btq_nbr = &out_nbr_list->wnm_nbr[out_nbr_list->count];
			btq_nbr->version = WL_RRM_NBR_RPT_VER;
			eacopy(&i5_bss->BSSID, &btq_nbr->bssid);
			htol32_ua_store(bssid_info, &btq_nbr->bssid_info);
			btq_nbr->reg = i5_ifr->opClass;
			if (btq_nbr->reg == 0) {
				blanket_get_global_rclass(i5_ifr->chanspec, &btq_nbr->reg);
			}
			btq_nbr->channel = wf_chspec_ctlchan(i5_ifr->chanspec);
			btq_nbr->phytype = phytype;
			btq_nbr->chanspec = htod16(i5_ifr->chanspec);
			btq_nbr->bss_trans_preference = DOT11_NGBR_BSSTRANS_PREF_SE_HIGHEST;

			/* MLIE: id| len| basic caps| common info| mld addr| link id */
			btq_nbr->mlie[btq_nbr->mlie_len] = DOT11_NGBR_MLIE_SE_ID;
			btq_nbr->mlie_len++;

			btq_nbr->mlie[btq_nbr->mlie_len] = EHT_ML_CTL_LEN + EHT_ML_COMMON_INFO_LEN +
				ETHER_ADDR_LEN + EHT_ML_LINK_ID_LEN;
			btq_nbr->mlie_len++;

			tmp_val = 0u;
			tmp_val |= (1u << EHT_ML_CTL_LINK_ID_PST_POS);
			htol16_ua_store(tmp_val, &btq_nbr->mlie[btq_nbr->mlie_len]);
			btq_nbr->mlie_len += 2;

			btq_nbr->mlie[btq_nbr->mlie_len] = EHT_ML_COMMON_INFO_LEN +
				ETHER_ADDR_LEN + EHT_ML_LINK_ID_LEN;
			btq_nbr->mlie_len++;

			eacopy(&i5_tbss->mld_addr, &btq_nbr->mlie[btq_nbr->mlie_len]);
			btq_nbr->mlie_len += ETHER_ADDR_LEN;

			btq_nbr->mlie[btq_nbr->mlie_len] = i5_ifr->link_id;
			btq_nbr->mlie_len++;

			out_nbr_list->count++;

			WBD_DEBUG("wnm btq neighbor[%d]: MLD["MACDBG"] BSSID["MACDBG"] link_id[%d] "
				"opclass[%u] channel[%d] bss_vndr_data is %s bssid_info[0x%x] "
				"phytype[%d] mlie_len[%d] \n", out_nbr_list->count,
				MAC2STRDBG(i5_bss->mld_addr), MAC2STRDBG(i5_bss->BSSID),
				i5_ifr->link_id, btq_nbr->reg, wf_chspec_ctlchan(i5_ifr->chanspec),
				bss_vndr_data ? "present" : "not available",
				bssid_info, phytype, btq_nbr->mlie_len);
		}
	}
}

/* Do Mandate and Opportunity steer */
static void
wbd_do_map_steer(wbd_slave_item_t *slave, ieee1905_steer_req *steer_req,
	ieee1905_sta_list *sta_info, ieee1905_bss_list *bss_info, int btm_supported,
	uint8 is_retry)
{
	uint bw  = 0;
	wbd_slave_steer_resp_cb_data_t *resp_cb_data = NULL;
	wl_wlif_bss_trans_data_t *ioctl_data;
	i5_dm_clients_type *sta = NULL;
	wbd_assoc_sta_item_t *assoc_sta = NULL;
	i5_dm_bss_type *i5_tbss, *i5_bss;
	wbd_bss_item_t *bss_vndr_data = NULL;
	int ret = WBDE_OK;
	uint16 bcn_prd = 0;
	int band;

	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_BSS((unsigned char*)&slave->wbd_ifr.bssid, i5_bss, &ret);

	/* Retrive the sta from BSS's assoclist */
	sta = wbd_ds_find_sta_in_bss_assoclist(i5_bss, (struct ether_addr*)&(sta_info->mac),
		&ret, &assoc_sta);
	if (!sta) {
		WBD_INFO("BSS["MACDBG"] STA["MACDBG"] Failed to find "
			"STA in assoclist. Error : %s\n",
			MAC2STRDBG(i5_bss->BSSID), MAC2STRDBG(sta_info->mac), wbderrorstr(ret));
		goto end;
	}
	WBD_ASSERT_ARG(assoc_sta, WBDE_INV_ARG);

#ifdef BCM_APPEVENTD
	/* Send steer start event to appeventd. */
	{
		int rssi = WBD_RCPI_TO_RSSI(sta->link_metric.rcpi[0]);
		wbd_appeventd_steer_start(APP_E_WBD_SLAVE_STEER_START, slave->wbd_ifr.ifr.ifr_name,
			(struct ether_addr*)&sta_info->mac, (struct ether_addr*)&bss_info->bssid,
			rssi, 0);
	}
#endif /* BCM_APPEVENTD */

	if (assoc_sta->status == WBD_STA_STATUS_WEAK) {
		assoc_sta->status = WBD_STA_STATUS_WEAK_STEERING;
	} else if (assoc_sta->status == WBD_STA_STATUS_STRONG) {
		assoc_sta->status = WBD_STA_STATUS_STRONG_STEERING;
	}

	/* For the BTM not supported, if a STA is an idle client or
	 * steer flag for 'disabling brute force for legacy active STA' is not set,
	 * do legacy steering.
	 */
	if (!btm_supported &&
		((assoc_sta->stats.idle_rate < slave->weak_sta_policy.t_idle_rate) ||
		!IS_LEGACY_ACT_STA_BRUTEFORCE_OFF(slave->steer_flags))) {
		wbd_do_legacy_sta_steer(slave, steer_req, sta_info, bss_info);
		goto end;
	}

	i5_tbss = wbd_ds_get_i5_bss_in_topology(bss_info->bssid, &ret);
	if (!i5_tbss) {
		if (I5_CLIENT_IS_ANY_MLO(sta)) {
			i5_tbss = i5DmFindAPMLDFromNetwork(bss_info->bssid, -1);
		}
	}

	if (i5_tbss) {
		bss_vndr_data = (wbd_bss_item_t*)i5_tbss->vndr_data;
	}

	/* Allocate memory for response callback data also fill the bss-trans data. */
	resp_cb_data = (wbd_slave_steer_resp_cb_data_t*)wbd_malloc(sizeof(*resp_cb_data), &ret);
	WBD_ASSERT();

	ioctl_data = &resp_cb_data->ioctl_data;
	ioctl_data->rclass = bss_info->target_op_class;

	/* For mlo clients add all the links of target device as wnm neighbors */
	if (i5_tbss && I5_CLIENT_IS_ANY_MLO(sta)) {
		i5_dm_interface_type *tbss_ifr = (i5_dm_interface_type*)WBD_I5LL_PARENT(i5_tbss);
		i5_dm_device_type *tbss_device = (i5_dm_device_type*)WBD_I5LL_PARENT(tbss_ifr);
		wbd_slave_fill_wnm_btq_nbrs(i5_tbss, &resp_cb_data->nbr_list);
		(void)wl_wlif_add_wnm_btq_nbr(slave->wlif_hdl, &resp_cb_data->nbr_list, TRUE);
		if (tbss_device == i5DmGetSelfDevice()) {
			ioctl_data->flags |= WLIFU_BSS_TRANS_FLAGS_TBSS_IN_SRCDEV;
		}
	}

	if (I5_CLIENT_IS_ANY_MLO(sta)) {
		ioctl_data->flags |= WLIFU_BSS_TRANS_FLAGS_MLO_STA;
	}

	band = blanket_opclass_to_band(bss_info->target_op_class);
	ret = blanket_get_bw_from_rc(bss_info->target_op_class, &bw);
	if (ret == WBDE_OK) {
		if (bw != WL_CHANSPEC_BW_320) {
			ioctl_data->chanspec = wf_channel2chspec(
				bss_info->target_channel, bw, band);
		}
		else {
			/* Force to use BW160, as BW320 is not yet supported in std for btq nbr */
			ioctl_data->chanspec = wf_channel2chspec(
				bss_info->target_channel, WL_CHANSPEC_BW_160, band);
			blanket_get_global_rclass(ioctl_data->chanspec, &(ioctl_data->rclass));
		}
	} else {
		WBD_WARNING("Invalid target rclass %d in steer req\n", bss_info->target_op_class);
	}

	/* If the STA does not support global operating class, use country rclass in steer req */
	/* Note: 6G supports only global operating class. So 'is global opclass supported' check
	* is not relevent for 6G. Also, rclass command is not working in some 2G radios
	* for 6G chanspecs. So do this check only for 2G and 5G radios
	*/
	if ((band != WL_CHANSPEC_BAND_6G) &&
		!blanket_is_global_rclass_supported(slave->wbd_ifr.ifr.ifr_name,
		(struct ether_addr*)&(sta_info->mac))) {
		blanket_get_rclass(slave->wbd_ifr.ifr.ifr_name, ioctl_data->chanspec,
			&(ioctl_data->rclass));
	}

	/* IF target bssid is not wildcard, block STA on all BSS except current and traget */
	if (!i5DmIsMacWildCard(bss_info->bssid)) {
		wbd_slave_send_assoc_control(slave->parent->parent->max.tm_blk_sta,
			steer_req->source_bssid, bss_info->bssid,
			(struct ether_addr*)sta_info->mac);
	}

	eacopy(&bss_info->bssid, &(ioctl_data->bssid));
	eacopy(&sta_info->mac, &(ioctl_data->addr));
	ioctl_data->timeout = slave->parent->parent->max.tm_blk_sta;
	ioctl_data->bssid_info = bss_vndr_data ? bss_vndr_data->bssid_info : 0;
	ioctl_data->phytype = bss_vndr_data ? bss_vndr_data->phytype : 0;
	ioctl_data->reason = bss_info->reason_code;
	if (IEEE1905_IS_STEER_MANDATE(steer_req->request_flags)) {
		unsigned short dissassociation_timer = 0;

		if (steer_req->request_flags & IEEE1905_STEER_FLAGS_BTM_ABRIDGED) {
			ioctl_data->flags |= WLIFU_BSS_TRANS_FLAGS_BTM_ABRIDGED;
		}
		if (btm_supported &&
			(steer_req->request_flags & IEEE1905_STEER_FLAGS_DISASSOC_IMNT)) {
			ioctl_data->flags |= WLIFU_BSS_TRANS_FLAGS_DISASSOC_IMNT;
			dissassociation_timer = steer_req->dissassociation_timer;
		}
		/* Disassoc timer from controller is in Time units and in BTM request it should be
		 * in TBTT
		 */
		blanket_get_beacon_period(slave->wbd_ifr.ifr.ifr_name, &bcn_prd);
		/* If the beacon period is 0, set it to 100 */
		if (bcn_prd == 0) {
			bcn_prd = 100;
			WBD_WARNING("In Slave["MACF"] Beacon period returned 0."
				"Set it to default 100\n", ETHER_TO_MACF(slave->wbd_ifr.bssid));
		}
		ioctl_data->disassoc_timer = (uint16)(dissassociation_timer / bcn_prd);
	} else {
		ioctl_data->flags |= WLIFU_BSS_TRANS_FLAGS_BTM_ABRIDGED;
		ioctl_data->disassoc_timer = 0x0000;
	}

	/* For legacy sta which is actively running traffic. Set the legacy active sta flag
	 * so the the steering lib does not use the brute force method to steer it.
	 */
	if (!blanket_is_bss_trans_supported(slave->wbd_ifr.ifr.ifr_name,
		(struct ether_addr*)sta_info->mac) &&
		(assoc_sta->stats.idle_rate >= slave->weak_sta_policy.t_idle_rate)) {
		ioctl_data->flags |= WLIFU_BSS_TRANS_FLAGS_LEGACY_ACTIVE_STA;
	}

	eacopy(&steer_req->neighbor_al_mac, &resp_cb_data->req_al_mac);
	resp_cb_data->request_flags = steer_req->request_flags;
	ioctl_data->post_resp_cb = wbd_slave_process_bss_trans_resp_cb;
	ioctl_data->post_resp_cb_data = resp_cb_data;

	/* Steer the client */
	ret = wl_wlif_do_bss_trans(slave->wlif_hdl, ioctl_data);
	WBD_INFO("Band[%d] In BSS "MACF" Steer STA "MACF" to BSSID "MACF" %ssent. "
		"ret=%d\n", slave->band, ETHER_TO_MACF(slave->wbd_ifr.bssid),
		ETHER_TO_MACF(ioctl_data->addr), ETHER_TO_MACF(ioctl_data->bssid),
		((ret != 0) ? "Not " : ""), ret);

end:
	/* If the BTM request is not sent free the callback data */
	if (ret && resp_cb_data) {
		free(resp_cb_data);
		resp_cb_data = NULL;
	}
	WBD_EXIT();
}

/* Get the BSS for the STA to steer */
static ieee1905_bss_list*
wbd_slave_map_get_bss_from_sta_index(ieee1905_steer_req *steer_req, uint8 sta_index)
{
	uint8 bss_index = 1;
	dll_t *item_p = NULL;
	ieee1905_bss_list *bssInfo = (ieee1905_bss_list*)dll_head_p(&steer_req->bss_list.head);

	if (steer_req->bss_list.count == 1) {
		return bssInfo;
	}

	/* Empty for loop to traverse through */
	for (item_p = dll_head_p(&steer_req->bss_list.head);
		!dll_end(&steer_req->bss_list.head, item_p) && bss_index < sta_index;
		item_p = dll_next_p(item_p), bss_index++) {

		bssInfo = (ieee1905_bss_list*)item_p;
	}

	if (item_p != NULL) {
		return bssInfo;
	}

	return NULL;
}

/* Check all the steering condition */
static int
wbd_slave_map_check_steering_condition(wbd_slave_item_t *slave, ieee1905_steer_req *steer_req,
	ieee1905_sta_list *sta_info, int *btm_supported)
{
	if (IEEE1905_IS_STEER_OPPORTUNITY(steer_req->request_flags) ||
		IEEE1905_IS_STEER_RSSI(steer_req->request_flags)) {
		/* In steering opportunity or RSSI bases, STAs mac address should not be in
		 * Local Steering Disallowed STA List
		 */
		if (ieee1905_is_sta_in_local_steering_disallowed_list(sta_info->mac)) {
			WBD_DEBUG("Band[%d] In BSS "MACF" STA "MACDBG" request_flags=%d "
				"in Local Steering Disallowed STA List\n",
				slave->band, ETHER_TO_MACF(slave->wbd_ifr.bssid),
				MAC2STRDBG(sta_info->mac), steer_req->request_flags);
			return 0;
		}
	}

	if (btm_supported && (*btm_supported != 0)) {
		/* In BTM Supported STAs mac address should not be in
		 * BTM Steering Disallowed STA list. If there do legacy based steering
		 */
		if (ieee1905_is_sta_in_BTM_steering_disallowed_list(sta_info->mac)) {
			WBD_DEBUG("Band[%d] In slave "MACF" STA "MACDBG" btm_supported=%d "
				" in BTM steering Disallowed list\n",
				slave->band, ETHER_TO_MACF(slave->wbd_ifr.bssid),
				MAC2STRDBG(sta_info->mac), *btm_supported);
			*btm_supported = 0;
			return 1;
		}
	}

	/* All conditions met. Ready to steer */
	return 1;
}

/* Callback from IEEE 1905 module when the agent gets STEER request */
void
wbd_slave_process_map_steer_request_cb(wbd_info_t *info, ieee1905_steer_req *steer_req)
{
	uint8 sta_index = 1;
	int ret = WBDE_OK;
	wbd_slave_item_t *slave = NULL;
	ieee1905_sta_list *staInfo;
	ieee1905_bss_list *bssInfo = NULL;
	dll_t *item_p, *next_p;
	int btm_supported = 1;
	WBD_ENTER();

	WBD_INFO("Callback from IEEE1905 Source BSSID["MACDBG"] Request Flag[0x%X] "
		"Opportunity[%d] DissassocTimer[%d]\n", MAC2STRDBG(steer_req->source_bssid),
		steer_req->request_flags, steer_req->opportunity_window,
		steer_req->dissassociation_timer);

	/* Choose Slave Info based on mac */
	WBD_SAFE_GET_SLAVE_ITEM(info, (struct ether_addr*)&steer_req->source_bssid, WBD_CMP_BSSID,
		slave, (&ret));

	for (item_p = dll_head_p(&steer_req->sta_list.head);
		!dll_end(&steer_req->sta_list.head, item_p);
		item_p = next_p, sta_index++) {

		next_p = dll_next_p(item_p);
		staInfo = (ieee1905_sta_list*)item_p;

		if (WBD_WNM_CHECK_ENAB(info->flags)) {
			btm_supported = blanket_is_bss_trans_supported(slave->wbd_ifr.ifr.ifr_name,
				(struct ether_addr*)staInfo->mac);
		}

		WBD_INFO("Band[%d] In slave["MACF"] Steer STA["MACDBG"] btm_supported[%d]\n",
			slave->band, ETHER_TO_MACF(slave->wbd_ifr.bssid),
			MAC2STRDBG(staInfo->mac), btm_supported);
		/* If all the steering conditions not met dont steer */
		if (!wbd_slave_map_check_steering_condition(slave, steer_req, staInfo,
			&btm_supported)) {
			WBD_INFO("Band[%d] In slave["MACF"] Steer STA["MACDBG"] "
				"Conditions not met\n",
				slave->band, ETHER_TO_MACF(slave->wbd_ifr.bssid),
				MAC2STRDBG(staInfo->mac));
			continue;
		}
		bssInfo = wbd_slave_map_get_bss_from_sta_index(steer_req, sta_index);
		wbd_do_map_steer(slave, steer_req, staInfo, bssInfo, btm_supported, 0);
	}

	/* In case of steer opportunity send the steer completed */
	if (IEEE1905_IS_STEER_OPPORTUNITY(steer_req->request_flags)) {
		WBD_INFO("Band[%d] In slave["MACF"] Send Steering Completed Message To["MACDBG"]\n",
			slave->band, ETHER_TO_MACF(slave->wbd_ifr.bssid),
			MAC2STRDBG(steer_req->neighbor_al_mac));
		ieee1905_send_steering_completed_message(steer_req);
	}

end:
	if (ret != 0) {
		WBD_WARNING("Source BSSID["MACDBG"] Request Flag[0x%X] "
			"Opportunity[%d] DissassocTimer[%d]. Steering Request Failed[%s]\n",
			MAC2STRDBG(steer_req->source_bssid), steer_req->request_flags,
			steer_req->opportunity_window, steer_req->dissassociation_timer,
			wbderrorstr(ret));
	}
	WBD_EXIT();
}

/* Callback from IEEE 1905 module when the agent gets block/unblock STA request */
void
wbd_slave_process_map_block_unblock_sta_request_cb(wbd_info_t *info,
	ieee1905_block_unblock_sta *block_unblock_sta)
{
	int ret = WBDE_OK;
	wbd_slave_item_t *slave = NULL;
	ieee1905_sta_list *staInfo;
	dll_t *item_p, *next_p;
	struct ether_addr sta;
	i5_dm_bss_type *i5_bss;
	i5_dm_clients_type *i5_sta;
	WBD_ENTER();

	WBD_INFO("Callback from IEEE1905 for (un)blocking[0x%x] STAs on BSSID["MACDBG"]\n",
		block_unblock_sta->unblock, MAC2STRDBG(block_unblock_sta->source_bssid));

	/* Choose Slave Info based on mac */
	WBD_SAFE_GET_SLAVE_ITEM(info, (struct ether_addr*)&block_unblock_sta->source_bssid,
		WBD_CMP_BSSID, slave, (&ret));

	for (item_p = dll_head_p(&block_unblock_sta->sta_list.head);
		!dll_end(&block_unblock_sta->sta_list.head, item_p);
		item_p = next_p) {

		next_p = dll_next_p(item_p);
		staInfo = (ieee1905_sta_list*)item_p;

		eacopy(staInfo->mac, &sta);

		if (block_unblock_sta->unblock == I5_CLIENT_ASSOC_CTRL_UNBLOCK) {
			/* UnBlock the STA on source BSSID */
			WBD_INFO("Unblocking STA["MACDBG"] on BSSID["MACDBG"]\n",
				MAC2STRDBG(staInfo->mac),
				MAC2STRDBG(block_unblock_sta->source_bssid));
			wl_wlif_unblock_mac(slave->wlif_hdl, sta, 0);
		} else if (block_unblock_sta->unblock == I5_CLIENT_ASSOC_CTRL_BLOCK) {
			/* Block the STA on source BSSID */
			WBD_INFO("Blocking STA["MACDBG"] on BSSID["MACDBG"]\n",
				MAC2STRDBG(staInfo->mac),
				MAC2STRDBG(block_unblock_sta->source_bssid));
			wl_wlif_block_mac(slave->wlif_hdl, sta,
				block_unblock_sta->time_period);
		} else if (block_unblock_sta->unblock == I5_CLIENT_ASSOC_CTRL_TIMED_BLOCK) {
			/* Block the STA on source BSSID */
			WBD_INFO("Blocking(Timed) STA["MACDBG"] on BSSID["MACDBG"]\n",
				MAC2STRDBG(staInfo->mac),
				MAC2STRDBG(block_unblock_sta->source_bssid));
			wl_wlif_block_mac(slave->wlif_hdl, sta,
				block_unblock_sta->time_period);
		} else if (block_unblock_sta->unblock == I5_CLIENT_ASSOC_CTRL_INDEFINITE_BLOCK) {
			/* Block the STA on source BSSID */
			WBD_INFO("Blocking(indefinite) STA["MACDBG"] on BSSID["MACDBG"]\n",
				MAC2STRDBG(staInfo->mac),
				MAC2STRDBG(block_unblock_sta->source_bssid));
			wl_wlif_block_mac(slave->wlif_hdl, sta, -1);
		}

		/* In case of timed and indefinite block, Disassociate any associated STA(s)
		 * specified in the request by sending them a disassociation frame with reason
		 * code AP_INITIATED (47)
		 */
		if ((block_unblock_sta->unblock == I5_CLIENT_ASSOC_CTRL_TIMED_BLOCK) ||
			(block_unblock_sta->unblock == I5_CLIENT_ASSOC_CTRL_INDEFINITE_BLOCK)) {
			i5_bss = wbd_ds_get_self_i5_bss(block_unblock_sta->source_bssid, &ret);
			if (i5_bss) {
				i5_sta = wbd_ds_find_sta_in_bss_assoclist(i5_bss, &sta, NULL, NULL);
				if (i5_sta) {
					WBD_INFO("%s: Disassoc STA["MACDBG"] from "
						"BSSID["MACDBG"]\n",
						slave->wbd_ifr.ifr.ifr_name,
						MAC2STRDBG(staInfo->mac),
						MAC2STRDBG(block_unblock_sta->source_bssid));
					blanket_disassoc_sta(slave->wbd_ifr.ifr.ifr_name, &sta,
						DOT11_RC_AP_INITIATED);
				}
			}
		}
	}

end:
	WBD_EXIT();
}

/* Callback from IEEE 1905 module for channel preference report */
void
wbd_slave_prepare_local_channel_preference(i5_dm_interface_type *i5_intf,
	ieee1905_chan_pref_rc_map_array *cp)
{
	int ret = WBDE_OK;
	char *buf;
	int i;
	ieee1905_radio_caps_type *RadioCaps = &i5_intf->ApCaps.RadioCaps;
	int rcaps_rc_count = RadioCaps->List ? RadioCaps->List[0] : 0, rc_allocated;
	uint8 *ptr = RadioCaps->List;
	uint16 bytes_to_rd, bytes_rd;
	const i5_dm_rc_chan_map_type *rc_chan_map;
	unsigned int reg_class_count = 0;

	WBD_ENTER();

	if (!ptr) {
		WBD_WARNING("Radiocaps list is empty \n");
		goto end;
	}

	rc_chan_map = i5DmGetRCChannelMap(&reg_class_count);

	/* skip first byte, as it contain number of opclass */
	ptr++;

	cp->rc_count = 0;
	rc_allocated = WBD_MAX_CHAN_PREF_RC_COUNT;
	buf = wbd_malloc((sizeof(ieee1905_chan_pref_rc_map) * rc_allocated), &ret);
	WBD_ASSERT();
	cp->rc_map = (ieee1905_chan_pref_rc_map *)buf;

	WBD_INFO("Prepare Local channel preference for ["MACF"]\n",
		ETHERP_TO_MACF(i5_intf->InterfaceId));

	bytes_to_rd = RadioCaps->Len;
	bytes_rd = 0;
	/* add rclass if chan info for supported channels becomes non prefered. */
	for (i = 0; (i < rcaps_rc_count) && (bytes_rd < bytes_to_rd); i++) {
		uint16 channel;
		uint16 chan_cnt;
		uint16 rclass_cnt;
		uint8 chan_bitmap[(MAXCHANNEL + 7) / NBBY] = {0};
		uint32 chanspec;
		radio_cap_sub_info_t *radio_sub_info = NULL;
		ieee1905_chan_pref_rc_map *rc_map = NULL;

		radio_sub_info = (radio_cap_sub_info_t *)ptr;

		/* consider only rclass supported by agent's interface */
		for (rclass_cnt = 0; rclass_cnt < reg_class_count; rclass_cnt++) {
			if (rc_chan_map[rclass_cnt].regclass == radio_sub_info->regclass) {
				break;
			}
		}
		if (rclass_cnt == reg_class_count) {
			WBD_ERROR(" Invalid RCLASS(%d) in RadipCaps for ["MACF"]. "
				"NOT expected, bail out\n", radio_sub_info->regclass,
				ETHERP_TO_MACF(i5_intf->InterfaceId));
			goto end;
		}
		/* exclude list of channels present in list from radio caps,
		 * these channels are being marked as non operable
		 */
		for (chan_cnt = 0; chan_cnt < radio_sub_info->n_chan; chan_cnt++) {
			setbit(chan_bitmap, radio_sub_info->list_chan[chan_cnt]);
		}

		for (chan_cnt = 0; chan_cnt < rc_chan_map[rclass_cnt].count; chan_cnt++) {
			uint bitmap = 0x00;
			/* few channels in radio capabilities marked as non operable, exclude them
			 * while prreparing channel preference for corresponding operating class
			 */
			if (isset(chan_bitmap, rc_chan_map[rclass_cnt].channel[chan_cnt])) {
				/* skip this channel */
				continue;
			}

			chanspec = blanket_prepare_chanspec(
				rc_chan_map[rclass_cnt].channel[chan_cnt],
				radio_sub_info->regclass, 0, 0);

			FOREACH_20_SB(chanspec, channel) {
				uint bitmap_sb = 0x00;
				ret = blanket_get_chan_info(i5_intf->ifname, channel,
					CHSPEC_BAND(chanspec), &bitmap_sb);
				if (ret < 0) {
					WBD_ERROR("chan_info failed for chan %d\n",
						rc_chan_map[rclass_cnt].channel[chan_cnt]);
					break;
				}
				if (!(bitmap_sb & WL_CHAN_VALID_HW) ||
					!(bitmap_sb & WL_CHAN_VALID_SW)) {
					ret = -1;
					break;
				}
				if (!(bitmap_sb & (WL_CHAN_RADAR | WL_CHAN_RESTRICTED |
					WL_CHAN_PASSIVE | WL_CHAN_INACTIVE))) {
					/* Highest preference channel */
					continue;
				}
				bitmap |= bitmap_sb;
			}
			/* get preference and reason */
			if (bitmap & WL_CHAN_RADAR) {
				/* If memory is not enough for adding regulatory class entry,
				 * reallocate it. Check for already allocated count against the
				 * regulatory classes count already stored in the preference list
				 */
				if (cp->rc_count >= rc_allocated) {
					char *tmp;
					int new_mem_len;
					int old_mem_len =
						sizeof(ieee1905_chan_pref_rc_map) * rc_allocated;

					WBD_WARNING("Memory is not enough for channel preference "
						"report, reallocate. Count[%d] Allocated[%d]\n",
						cp->rc_count, rc_allocated);
					rc_allocated += 10; /* 10 more regulatory class for now */
					new_mem_len =
						sizeof(ieee1905_chan_pref_rc_map) * rc_allocated;
					tmp = (char*)wbd_realloc(buf, old_mem_len,
							new_mem_len, &ret);
					WBD_ASSERT();
					buf = tmp;
					cp->rc_map = (ieee1905_chan_pref_rc_map *)buf;
				}
				rc_map = &cp->rc_map[cp->rc_count];
				/* Add channel as non-oprable to prefernce TLV if radar detected.
				 * Channle count is always 1 because we add each channel separtely.
				 */
				if (bitmap & (WL_CHAN_INACTIVE | WL_CHAN_RESTRICTED)) {
					rc_map->channel[0] =
						rc_chan_map[rclass_cnt].channel[chan_cnt];
					rc_map->count = 1;
					rc_map->pref = IEEE1905_CHAN_PREF_NON_OP;
					rc_map->reason = (bitmap & WL_CHAN_INACTIVE) ?
						I5_REASON_RADAR : I5_REASON_UNSPECFIED;
					rc_map->regclass = radio_sub_info->regclass;
					cp->rc_count++;
				}
			}
		}
		ptr += sizeof(radio_cap_sub_info_t) + radio_sub_info->n_chan;
		bytes_rd += sizeof(radio_cap_sub_info_t) + radio_sub_info->n_chan;
	}
end:
	WBD_EXIT();
}

/* Process Non-operable Chspec Update of an IFR, & Send Consolidated Exclude list to ACSD */
int
wbd_slave_process_nonoperable_channel_update(i5_dm_interface_type *in_ifr)
{
	int ret = WBDE_OK, cli_ver = 1, sock_options = 0x0000, final_ch_count = 0;
	int final_chlist_sz = 0, tmpbuf_sz = 0;
	wbd_info_t *info = wbd_get_ginfo();
	wbd_com_handle *com_hndl = NULL;
	wbd_ifr_item_t *ifr_vndr_data;
	char *final_chlist = NULL, *tmpbuf = NULL;

	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(in_ifr, WBDE_INV_ARG);
	WBD_ASSERT_ARG(in_ifr->vndr_data, WBDE_INV_ARG);
	ifr_vndr_data = (wbd_ifr_item_t *)in_ifr->vndr_data;

	/* Max Possible length of a comma separated string having Non-Operable Chanspecs in a radio.
	 * e.g. : 0xd024,0xd028,0xd032   and so on, for each entry 7 char needed including comma
	 */
	final_chlist_sz = MAP_MAX_NONOP_CHSPEC * 7;
	tmpbuf_sz = WBD_MAX_BUF_256 + final_chlist_sz;

	final_chlist = (char*)wbd_malloc(final_chlist_sz, &ret);
	WBD_ASSERT();
	tmpbuf = (char*)wbd_malloc(tmpbuf_sz, &ret);
	WBD_ASSERT();

	/* Convert DYNAMIC ChspecList to Str of Hex separated by space */
	ret = wbd_convert_chspeclist_to_string(final_chlist, final_chlist_sz,
		&ifr_vndr_data->pref0_exclude_chlist);

	/* Count total # of Exclude Chanspecs to be send to ACSD */
	final_ch_count = ifr_vndr_data->pref0_exclude_chlist.count;

	/* Replace all occurrences of a char ' ' with ',' to send to ACSD */
	wbd_strrep(final_chlist, ' ', ',');
	WBD_DEBUG("IFR[%s] Send Exclude Chspeclist CNT[%d] len [%d] to ACSD : [%s]\n",
		in_ifr->ifname, final_ch_count, final_chlist_sz, final_chlist);

	snprintf(tmpbuf, tmpbuf_sz, "set&ifname=%s&param=excludechspeclist&value=%d"
		"&nexclude=%d&excludelist=%s",
		in_ifr->ifname, cli_ver, final_ch_count, final_chlist);

	sock_options = WBD_COM_FLAG_CLIENT | WBD_COM_FLAG_BLOCKING_SOCK
			| WBD_COM_FLAG_NO_RESPONSE;

	com_hndl = wbd_com_init(info->hdl, INVALID_SOCKET, sock_options, NULL, NULL, info);

	if (!com_hndl) {
		WBD_ERROR("IFR[%s] Failed to initialize the communication module to forward "
			"Exclude Chspeclist CNT[%d] to ACSD: [%s].\n",
			in_ifr->ifname, final_ch_count, final_chlist);
		ret = WBDE_COM_ERROR;
		goto end;
	}

	/* Send the command to ACSD */
	ret = wbd_com_connect_and_send_cmd(com_hndl, ACSD_DEFAULT_CLI_PORT,
		WBD_LOOPBACK_IP, tmpbuf, NULL);
	WBD_CHECK_MSG("IFR[%s] Failed to forward "
		"Exclude Chspeclist CNT[%d] to ACSD: [%s]. Error : %s\n",
		in_ifr->ifname, final_ch_count, final_chlist, wbderrorstr(ret));

end:
	if (com_hndl) {
		wbd_com_deinit(com_hndl);
	}
	if (final_chlist) {
		free(final_chlist);
	}
	if (tmpbuf) {
		free(tmpbuf);
	}
	WBD_EXIT();
	return ret;
}

/* Returns TRUE if preference is same for all the supported Regulatory class of Radio
 * (except non-operable preference) or Regulatory class of Radio is empty
 */
static bool
wbd_slave_is_same_pref_for_each_rclass(ieee1905_chan_pref_rc_map *rc_map,
	unsigned char rc_count, uint8 band)
{
	bool ret = FALSE;
	int i, rc_first, rc_last, rc_total = 1;
	int rc_cnt = 0;
	int pref = IEEE1905_CHAN_PREF_NON_OP;

	WBD_ENTER();

	if (!rc_map)
		goto end;

	if (band & BAND_2G) {
		rc_first = REGCLASS_24G_FIRST;
		rc_last = REGCLASS_24G_LAST;
	} else if (band & (BAND_5GL | BAND_5GH)) {
		if (band == BAND_5GL) {
			rc_first = REGCLASS_5GL_FIRST;
			rc_last = REGCLASS_5GL_40MHZ_LAST;
			/* 5GL opclasses are not continuous. 115 - 120 and 128 - 130.
			 * Handle 128 - 130 as special case
			 */
			rc_total += REGCLASS_5G_LAST - REGCLASS_5G_40MHZ_LAST;
		} else if (band == BAND_5GH) {
			rc_first = REGCLASS_5GH_FIRST;
			rc_last = REGCLASS_5GH_LAST;
		} else {
			rc_first = REGCLASS_5G_FIRST;
			rc_last = REGCLASS_5G_LAST;
		}
	} else if (band & BAND_6G) {
		rc_first = REGCLASS_6G_FIRST;
		rc_last = REGCLASS_6G_LAST;
	} else {
		goto end;
	}
	rc_total += rc_last - rc_first;

	for (i = 0; i < rc_count; i++) {
		if ((rc_map[i].regclass >= rc_first && rc_map[i].regclass <= rc_last) ||
			(band == BAND_5GL &&
				rc_map[i].regclass > REGCLASS_5G_40MHZ_LAST &&
				rc_map[i].regclass <= REGCLASS_5G_LAST)) {
			rc_cnt++;

			if (rc_map[i].pref == IEEE1905_CHAN_PREF_NON_OP) {
				goto end;
			}

			if (pref == IEEE1905_CHAN_PREF_NON_OP) {
				pref = rc_map[i].pref;
				continue;
			}

			if (pref != rc_map[i].pref) {
				goto end;
			}
		}
	}

	WBD_INFO("Currnet Radio Band 0x%x, rc[%d: %d ~ %d], included rc_cnt %d\n",
		band, rc_total, rc_first, rc_last, rc_cnt);
	if ((rc_cnt == 0) || (rc_total == rc_cnt)) {
		ret = TRUE;
	}
end:
	WBD_EXIT();
	return ret;
}

/* Callback from IEEE 1905 module when the agent gets Channel Selection request */
void
wbd_slave_process_chan_selection_request_cb(wbd_info_t *info, i5_dm_device_type *i5_device,
	i5_dm_interface_type *pdmif, ieee1905_chan_pref_rc_map_array *cp,
	unsigned char rclass_local_count, ieee1905_chan_pref_rc_map *local_chan_pref)
{
	wl_uint32_list_t *chlist = NULL;
	ieee1905_radio_caps_type *RadioCaps;
	int buflen;
	int ret = WBDE_OK;
	int i, j, k;
	int is_valid = 0;
	int min_pref = IEEE1905_CHAN_PREF_15;
	int rcidx;
	int rcaps_rc_count;
	uint8 channel;
	bool is_center_channel_opclass;

	WBD_ENTER();

	if (!cp) {
		WBD_ERROR("NULL data channel selection request\n");
		goto end;
	}

	WBD_INFO("Received channel selection request for interface ["MACF"]\n",
		ETHERP_TO_MACF(pdmif->InterfaceId));
	RadioCaps = &pdmif->ApCaps.RadioCaps;
	rcaps_rc_count = RadioCaps->List ? RadioCaps->List[0]: 0;

	blanket_get_global_rclass(pdmif->chanspec, &pdmif->opClass);

	if (I5_IS_BSS_STA(pdmif->mapFlags) && (cp->rc_count == 0 ||
		wbd_slave_is_same_pref_for_each_rclass(cp->rc_map, cp->rc_count, pdmif->band))) {
		i5_dm_device_type *i5_device_cntrl;
		i5_dm_interface_type *i5_upstream_ifr;

		/* If upstream connection is not through this wireless Interface,
		 * let acsd select channel since controller has no preference
		 */
		i5_device_cntrl = i5DmFindController();
		if (i5_device_cntrl && i5_device_cntrl->psock) {
			i5_upstream_ifr = i5DmInterfaceFind(i5_device,
				((i5_socket_type*)i5_device_cntrl->psock)->u.sll.mac_address);
			if (!i5_upstream_ifr ||
				(eacmp(i5_upstream_ifr->InterfaceId, pdmif->InterfaceId) != 0)) {
				WBD_INFO("Let acsd select channel for["MACF"], since controller has"
					" no preference\n", ETHERP_TO_MACF(pdmif->InterfaceId));
				wbd_slave_restart_acsd(pdmif);
			}
		}
		goto end;
	}
	/* For multi channel operation, check if the current channel is valid. If it is
	 * valid skip setting channel. Same rule is applicable for dedicated backhaul
	 * interface, if single channel backhaul operation is not enabled
	 */
	/* Mutli Channel mode is enabled on IFR validate current channel skip setting channel */
	if (WBD_MCHAN_ENAB_ON_BAND(info->mchan_band, pdmif->band) ||
		(WBD_IS_DEDICATED_BACKHAUL(pdmif->mapFlags) &&
		(!WBD_IS_SCHAN_BH_ENABLED(info->flags)))) {
		if (CHSPEC_IS20(pdmif->chanspec) ||
			(!(pdmif->band & BAND_6G) && CHSPEC_IS40(pdmif->chanspec))) {
			is_center_channel_opclass = FALSE;
			channel = wf_chspec_ctlchan(pdmif->chanspec);
		} else {
			is_center_channel_opclass = TRUE;
			channel = CHSPEC_CHANNEL(pdmif->chanspec);
		}

		is_valid = blanket_check_channel_validity(cp->rc_map, cp->rc_count,
			pdmif->opClass, channel, IEEE1905_CHAN_PREF_1);

		if (is_valid && is_center_channel_opclass) {
			is_valid = blanket_check_control_channel_validity(pdmif->band,
				wf_chspec_ctlchan(pdmif->chanspec), cp->rc_map, cp->rc_count);
		}

		if (is_valid) {
			WBD_INFO("Current channel is valid\n");
		} else {
			WBD_INFO("Current channel is Invalid. Let acsd select channel for["
				MACF"]\n", ETHERP_TO_MACF(pdmif->InterfaceId));
			wbd_slave_restart_acsd(pdmif);
		}
		goto end;
	} else if (!MAP_IS_CONTROLLER(info->map_mode)) {
		WBD_DEBUG("set acs mode fix chanspec for radio:["MACF"] \n",
			ETHERP_TO_MACF(pdmif->InterfaceId));

		/* Set mode of ACS running on Repeater to Fixed Chanspec */
		wbd_slave_set_acsd_mode(pdmif, ACS_MODE_FIXCHSPEC);
	}

	/* Get list of chanspecs */
	buflen = (MAX_CHANSPECS) * sizeof(uint32);

	chlist =  (wl_uint32_list_t *)wbd_malloc(buflen, &ret);
	WBD_ASSERT_MSG(" Failed to allocate memory for chanspecs\n");

	ret = blanket_get_chanspecs_list(pdmif->ifname, chlist, buflen);
	if ((ret != WBDE_OK) || !chlist->count) {
		WBD_ERROR("Getting chanspecs failed\n");
		goto end;
	}
setchannel:
	/* Starting with last chanspec so that higher bandwidth chanspec is considered first */
	for (i = chlist->count - 1; i >= 0; i--) {
		uint8 rclass;
		int invalid = 1;
		uint8 ctrl_channel;

		ctrl_channel = wf_chspec_ctlchan(chlist->element[i]);
		/* Skip non PSC channels in 6G */
		if ((pdmif->band & BAND_6G) && (ctrl_channel % 16 != 5)) {
			continue;
		}
		if (CHSPEC_IS20(chlist->element[i]) ||
			(!(pdmif->band & BAND_6G) && CHSPEC_IS40(chlist->element[i]))) {
			channel = ctrl_channel;
		} else {
			channel = CHSPEC_CHANNEL(chlist->element[i]);
		}

		if (blanket_get_global_rclass(chlist->element[i], &rclass) != WBDE_OK) {
			WBD_INFO("Failed to get rclass for chanspec: 0x%x\n", chlist->element[i]);
			continue;
		}
		if (rclass < 81 || rclass > 137) {
			WBD_INFO("Invalid regclass: %d for chanspec: 0x%x\n",
				rclass, chlist->element[i]);
			continue;
		}

		for (j = 0, rcidx = 1; j < rcaps_rc_count && rcidx < RadioCaps->Len; j++) {
			int ch_count;
			uint8 rc = RadioCaps->List[rcidx++];

			rcidx++; /* Max Transmit power */
			ch_count = RadioCaps->List[rcidx++];

			if (rc != rclass) {
				rcidx += ch_count;
				continue;
			}

			invalid  = 0;
			for (k = 0; k < ch_count && rcidx < RadioCaps->Len; k++, rcidx++) {
				if (RadioCaps->List[rcidx] == channel) {
					invalid = 1;
					break;
				}
			}
			break;
		}
		if (invalid) {
			continue;
		}
		WBD_DEBUG("regclass: %d chanspec[%d]: 0x%x\n", rclass, i, chlist->element[i]);

		/* check channel validity in local preference list */
		is_valid = blanket_check_channel_validity(local_chan_pref,
			rclass_local_count, rclass, channel, min_pref);
		if (!is_valid)
			continue;

		/* check channel validity in master preference list */
		is_valid = blanket_check_channel_validity(cp->rc_map,
			cp->rc_count, rclass, channel, min_pref);

		if (is_valid) {
			WBD_DEBUG("shortlisted channel. (Regulatory Class: %d, Chanspec: 0x%x)\n",
				rclass, chlist->element[i]);
			if ((ctrl_channel == channel) || blanket_check_control_channel_validity(
				pdmif->band, ctrl_channel, cp->rc_map, cp->rc_count)) {
				WBD_INFO("Found valid channel. (Regulatory Class: %d, "
					"Chanspec: 0x%x)\n", rclass, chlist->element[i]);
				if (chlist->element[i] == pdmif->chanspec) {
					WBD_INFO("Selected current chanspec(0x%x) itself. "
						"skip set chanspec\n", pdmif->chanspec);
					goto end;
				}
				/* Set chanspec through ACSD deamon running on ACCESS POINT */
				wbd_slave_set_chanspec_through_acsd(chlist->element[i],
					WL_CHAN_REASON_CSA, pdmif);
				break;
			}
		}
	}
	if (i < 0) {
		/* Reduce Preference and try again */
		min_pref--;
		if (min_pref > 0) {
			goto setchannel;
		} else {
			pdmif->chan_sel_resp_code = I5_CHAN_SEL_RESP_CODE_DECLINE_1;
			WBD_ERROR("No valid channels found for ["MACF"]. skipping channel switch\n",
				ETHERP_TO_MACF(pdmif->InterfaceId));
		}
	}
end:
	if (chlist)
		free(chlist);
	WBD_EXIT();
}

/* Callback from IEEE 1905 module when the agent gets set tx power limit */
void
wbd_slave_process_set_tx_power_limit_cb(wbd_info_t *info,
	char *ifname, unsigned char tx_power_limit)
{
	int txpwr, max_pwr, olpc_thresh;
	bool force_olpc_cal = FALSE;
	wbd_txpwr_arg_t *param = NULL;
	chanspec_t chspec = 0x0;
	int ret = WBDE_OK;

	WBD_ENTER();

	if (!ifname) {
		WBD_ERROR("NULL ifname - Set tx power limit\n");
		goto end;
	}

	/* Get the Maximum Tx Power of the radio */
	blanket_get_chanspec(ifname, &chspec);
	blanket_get_chanspec_txpwr_max(ifname, chspec, &max_pwr);

	/* Get the OLPC threshold */
	olpc_thresh = blanket_get_config_val_int(NULL, NVRAM_MAP_OLPC_THRESH, WBD_OLPC_THRESH_DEF);

	/* Convert tx_power_limit to qdBm */
	txpwr = MIN((max_pwr * 4 - WBD_TXPWRBCKOF_DEF), tx_power_limit * 4);

	if (WBD_IS_MAP_CERT(info->flags) && (txpwr < (olpc_thresh * 4))) {
		WBD_ERROR("Set txpwr to olpc threshold %dqdBm and Set force olpc caliberation\n",
			olpc_thresh * 4);
		blanket_set_txpwr(ifname, olpc_thresh * 4);
		blanket_set_olpc_cal(ifname);
		force_olpc_cal = TRUE;
	}

	if (force_olpc_cal) {
		param = (wbd_txpwr_arg_t*)wbd_malloc(sizeof(*param), &ret);
		WBD_ASSERT_MSG("Failed to allocate txpwr callback param\n");
		WBDSTRNCPY(param->ifname, ifname, sizeof(param->ifname));
		param->txpwr = txpwr;
		ret = wbd_add_timers(info->hdl, param, WBD_SEC_MICROSEC(1),
			wbd_slave_set_txpwr_cb, 0);
		if (ret != WBDE_OK) {
			free(param);
			WBD_ERROR("Failed to create timer to set tx pwr limit\n");
			goto end;
		}
		WBD_ERROR("ifname: %s Added timer to set tx pwr limit: "
				"tx_pwer_limit[%ddBm] max_pwr[%ddBm] txpwr [%dqdBm]\n",
				ifname, tx_power_limit, max_pwr, txpwr);
	} else {
		WBD_ERROR("ifname: %s Setting tx pwr limit: "
			"tx_pwer_limit[%ddBm] max_pwr[%ddBm] txpwr [%dqdBm]\n",
			ifname, tx_power_limit, max_pwr, txpwr);
		blanket_set_txpwr(ifname, txpwr);
	}
end:
	WBD_EXIT();
}

/* Callback from IEEE 1905 module to get the backhual link metric */
int
wbd_slave_process_get_backhaul_link_metric_cb(wbd_info_t *info, char *ifname,
	unsigned char *interface_mac, ieee1905_backhaul_link_metric *metric)
{
	int ret = WBDE_OK;
	sta_info_t sta_info;
	int rssi = 0, rate;
	char is_dwds = 0;
	blanket_counters_t counters;
	char prefix[IFNAMSIZ] = {0};
	unsigned short link_available = 0;

	/* Get prefix of the interface from Driver */
	blanket_get_interface_prefix(ifname, prefix, sizeof(prefix));

	if (strcmp(blanket_nvram_prefix_safe_get(prefix, "mode"), "sta")) {
		is_dwds = 1;
	}

	/* If it is DWDS AP */
	if (is_dwds) {
		ret = blanket_get_rssi(ifname, (struct ether_addr*)interface_mac, &rssi);
		WBD_ASSERT();

		/* get other stats from STA_INFO iovar */
		ret = blanket_get_sta_info(ifname, (struct ether_addr*)interface_mac, &sta_info);
		WBD_ASSERT_MSG("%s: bSTA["MACF"] STA_INFO iovar failed. %s\n", ifname,
			ETHERP_TO_MACF(interface_mac), wbderrorstr(ret));

		metric->txPacketErrors = (unsigned int)dtoh32(sta_info.tx_failures);
		metric->transmittedPackets = (unsigned int)dtoh32(sta_info.tx_tot_pkts);
		metric->receivedPackets = (unsigned int)dtoh32(sta_info.rx_tot_pkts);

		metric->macThroughPutCapacity = (unsigned short)(dtoh32(sta_info.tx_rate) / 1000);
	} else {
		/* Its a DWDS STA */
		ret = blanket_get_rssi(ifname, NULL, &rssi);
		bzero(&counters, sizeof(counters));
		ret = blanket_get_counters(ifname, &counters);
		WBD_ASSERT();

		metric->txPacketErrors = (unsigned int)counters.txerror;
		metric->transmittedPackets = (unsigned int)counters.txframe;
		metric->receivedPackets = (unsigned int)counters.rxframe;
		metric->rxPacketErrors = (unsigned int)counters.rxerror;

		/* get rate */
		blanket_get_rate(ifname, &rate);
		metric->macThroughPutCapacity = (unsigned short)(rate);
	}

	metric->rssi = (signed char)rssi;
	wbd_wl_get_link_availability(ifname, &link_available);
	metric->linkAvailability = (link_available < 100) ? link_available : 100;

	WBD_INFO("Ifname[%s] MAC["MACDBG"] DWDS %s txPacketErrors %d transmittedPackets %d "
		"receivedPackets %d rxPacketErrors %d RSSI[%d (%d)] macThroughPutCapacity %d\n",
		ifname, MAC2STRDBG(interface_mac), (is_dwds ? "AP" : "STA"), metric->txPacketErrors,
		metric->transmittedPackets, metric->receivedPackets, metric->rxPacketErrors,
		metric->rssi, WBD_RSSI_TO_RCPI(metric->rssi), metric->macThroughPutCapacity);

end:
	return ret;
}

/* Callback of the timer to process Backhual STEER Request by Agent */
void
wbd_slave_process_bh_steer_request_cb(bcm_usched_handle *hdl, void *arg)
{
	int ret = WBDE_OK;
	bool is_ifr_changed = FALSE, send_response = FALSE;
	char prefix[IFNAMSIZ] = {0};
	wbd_bh_steer_check_arg_t *param_cb = NULL;
	i5_dm_interface_type *i5_ifr, *i5_ifr_main;
	i5_dm_bss_type *i5_t_bss;
	wbd_best_bsta_ident_info_t *bsta_info;
	i5_dm_device_type *i5_self_device;
	ieee1905_backhaul_steer_msg *bh_steer_req = (ieee1905_backhaul_steer_msg *)arg;
	wbd_info_t *info = wbd_get_ginfo();
	char *ifname = NULL;
	WBD_ENTER();

	if (!bh_steer_req) {
		WBD_ERROR("NULL backhaul steer request received\n");
		goto end;
	}

	i5_self_device = i5DmGetSelfDevice();
	i5_ifr_main = i5DmFindMainMLOLinkInterface();
	if ((i5_ifr = i5DmInterfaceFind(i5_self_device, bh_steer_req->bh_sta_mac)) == NULL) {
		WBD_WARNING("IFR["MACDBG"] not found\n", MAC2STRDBG(bh_steer_req->bh_sta_mac));
		goto free_arg;
	}

	if (I5_IS_IFR_BSTA_MLO_ENAB(i5_ifr->flags)) {
		/* Get the target BSS for any link */
		i5_t_bss = i5DmFindAPMLDFromNetwork(bh_steer_req->trgt_bssid, -1);
		if (!i5_t_bss) {
			WBD_WARNING("Target AP MLD BSS["MACF"] not found\n",
				ETHERP_TO_MACF(bh_steer_req->trgt_bssid));
		}
		if (i5_t_bss && I5_BSS_IS_MLO_ENAB(i5_t_bss)) {
			WBD_DEBUG("Target BSS["MACF"] and bSTA["MACF"] is MLO enabled\n",
				ETHERP_TO_MACF(bh_steer_req->trgt_bssid),
				ETHERP_TO_MACF(i5_ifr->InterfaceId));
			/* If the interface is not main link, we need to start associating on main
			 * link
			 */
			if (!I5_IFR_IS_MAIN_LINK(i5_ifr)) {
				if (i5_ifr_main == NULL) {
					WBD_WARNING("Unable to find Main MLO link in bSTA "
						"device["MACF"]\n",
						ETHERP_TO_MACF(i5_self_device->DeviceId));
					goto free_arg;
				}

				WBD_INFO("bSTA["MACF"] is not main link. Main link is ["MACF"]\n",
					ETHERP_TO_MACF(i5_ifr->InterfaceId),
					ETHERP_TO_MACF(i5_ifr_main->InterfaceId));
				i5_ifr = i5_ifr_main;
				is_ifr_changed = TRUE;
			}
		}
		if (eacmp(i5_ifr->bsta_peer_mld, bh_steer_req->trgt_bssid) == 0) {
			WBD_WARNING("bSTA peer MLD["MACF"] and Target AP MLD["MACF"] "
				"both are same. So do not issue steer\n",
				ETHERP_TO_MACF(i5_ifr->bsta_peer_mld),
				ETHERP_TO_MACF(bh_steer_req->trgt_bssid));
			bh_steer_req->resp_status_code = 0; /* Success */
			send_response = TRUE;
			goto free_arg;
		}
	}

	ifname = i5_ifr->ifname;

	/* If Channel Scan is running, Re-try the Backhual STEER after 500ms */
	if (I5_IS_CHSCAN_RUNNING(i5_ifr->flags) ||
		(i5_ifr_main && I5_IS_CHSCAN_RUNNING(i5_ifr_main->flags))) {

		WBD_INFO("Channel Scan is running, Re-try Backhual STEER after 500ms.\n");

		wbd_remove_timers(hdl, wbd_slave_process_bh_steer_request_cb, arg);
		ret = wbd_add_timers(hdl, arg, WBD_MSEC_USEC(500),
			wbd_slave_process_bh_steer_request_cb, 0);
		if (ret != WBDE_OK) {
			WBD_WARNING("Failed to create Timer to process Backhaul STEER Request\n");
			goto free_arg;
		}

		goto end;
	}

	WBD_ASSERT_ARG(i5_ifr->vndr_data, WBDE_INV_ARG);
	bsta_info = &info->wbd_slave->best_bsta_info;

	/* Get prefix of the interface from Driver */
	blanket_get_interface_prefix(ifname, prefix, sizeof(prefix));

	if (strcmp(blanket_nvram_prefix_safe_get(prefix, NVRAM_MODE), "sta")) {
		WBD_ERROR("Not a STA inteface\n");
		goto free_arg;
	}

	if (blanket_get_config_val_uint(prefix, NVRAM_MAP, 0) != IEEE1905_MAP_FLAG_STA) {
		WBD_ERROR("Interface not mapped as STA\n");
		goto free_arg;
	}

	WBD_INFO("Received callback: Backhaul STA["MACDBG"] is moving to BSSID["MACDBG"]\n",
		MAC2STRDBG(bh_steer_req->bh_sta_mac), MAC2STRDBG(bh_steer_req->trgt_bssid));

	wbd_blanket_do_backhaul_sta_steer(prefix, ifname, bh_steer_req,
		is_ifr_changed, i5_ifr_main);

	if ((param_cb = malloc(sizeof(*param_cb))) == NULL) {
		WBD_ERROR("Error allocating bytes for callback params\n");
		goto free_arg;
	}
	param_cb->bh_steer_msg = bh_steer_req;
	WBDSTRNCPY(param_cb->ifname, ifname, sizeof(param_cb->ifname));
	WBDSTRNCPY(param_cb->prefix, prefix, sizeof(param_cb->prefix));
	param_cb->check_cnt = 30;
	param_cb->is_ifr_changed = is_ifr_changed;
	if (wbd_add_timers(info->hdl, param_cb, WBD_SEC_MICROSEC(1),
		wbd_slave_check_bh_join_timer_cb, 1) == WBDE_OK) {
		/* Store the BSSID and STA MAC address for choosing best backhaul STA */
		eacopy(bh_steer_req->trgt_bssid, bsta_info->bh_steer_bssid);
		eacopy(bh_steer_req->bh_sta_mac, bsta_info->bh_steer_sta);
		goto end;
	} else {
		WBD_WARNING("Failed to create timer for checking if backhaul STA joined "
			"to target bssid["MACF"]\n", ETHERP_TO_MACF(bh_steer_req->trgt_bssid));
		free(param_cb);
	}
free_arg:
	if (send_response) {
		ieee1905_send_bh_steering_repsonse(bh_steer_req);
	}
	free(bh_steer_req);
end:
	WBD_EXIT();
}

/* Find mld unit in SSID to MLD Unit mapping table */
static wbd_slave_ssid_mldunit_map_t*
wbd_slave_find_mldunit_in_ssid_mldunit_map(int8 mld_unit)
{
	wbd_slave_ssid_mldunit_map_t *ssid_mldunit, *ret_ssid_mldunit = NULL;
	dll_t *ssid_mldunit_item_p;
	WBD_ENTER();

	foreach_glist_item(ssid_mldunit_item_p, wbd_get_ginfo()->wbd_slave->ssid_mld_unit_map) {

		ssid_mldunit = (wbd_slave_ssid_mldunit_map_t*)ssid_mldunit_item_p;

		/* Match MLD unit */
		if (mld_unit == ssid_mldunit->mld_unit) {
			ret_ssid_mldunit = ssid_mldunit;
			goto end;
		}
	}

end:
	WBD_EXIT();
	return ret_ssid_mldunit;
}

/* Find SSID in SSID to MLD Unit mapping table */
static wbd_slave_ssid_mldunit_map_t*
wbd_slave_find_ssid_in_ssid_mldunit_map(ieee1905_ssid_type *ssid)
{
	wbd_slave_ssid_mldunit_map_t *ssid_mldunit = NULL, *ret_ssid_mldunit = NULL;
	dll_t *ssid_mldunit_item_p;
	WBD_ENTER();

	foreach_glist_item(ssid_mldunit_item_p, wbd_get_ginfo()->wbd_slave->ssid_mld_unit_map) {

		ssid_mldunit = (wbd_slave_ssid_mldunit_map_t*)ssid_mldunit_item_p;

		/* Match SSID */
		if (WBD_SSIDS_MATCH(ssid_mldunit->ssid, *ssid)) {
			ret_ssid_mldunit = ssid_mldunit;
			goto end;
		}
	}

end:
	WBD_EXIT();
	return ret_ssid_mldunit;
}

/* Add SSID in SSID to MLD Unit mapping table. If mld unit already exists, just update the values */
wbd_slave_ssid_mldunit_map_t*
wbd_slave_add_ssid_in_ssid_mldunit_map(ieee1905_ssid_type *ssid, int8 mld_unit)
{
	bool found = TRUE;
	wbd_slave_ssid_mldunit_map_t *new_node = NULL;
	WBD_ENTER();

	/* If mld unit is already present, then no need to create the new node, just update
	 * the values
	 */
	new_node = wbd_slave_find_mldunit_in_ssid_mldunit_map(mld_unit);
	if (new_node == NULL) {
		new_node = (wbd_slave_ssid_mldunit_map_t*)wbd_malloc(sizeof(*new_node), NULL);
		if (new_node == NULL) {
			goto end;
		}
		found = FALSE;
	} else {
		bzero(&new_node->ssid, sizeof(new_node->ssid));
	}

	memcpy(&new_node->ssid, ssid, sizeof(new_node->ssid));
	new_node->mld_unit = mld_unit;
	if (!found) {
		wbd_ds_glist_append(&wbd_get_ginfo()->wbd_slave->ssid_mld_unit_map,
			(dll_t *) new_node);
	}
	WBD_DEBUG("%s SSID %s len %d and MLDUnit %d to SSID MLD Unit MAP\n",
		(found ? "Update" : "Add"), (char*)new_node->ssid.SSID, new_node->ssid.SSID_len,
		new_node->mld_unit);

end:
	WBD_EXIT();
	return new_node;
}

/* Remove ifnames from the list */
static int
wbd_slave_remove_ifname_from_list(char *vif_name, char *nvname)
{
	char interface_list[NVRAM_MAX_VALUE_LEN] = {0}, *str = NULL;
	int interface_list_size = sizeof(interface_list), ret;

	/* Remove from lan_ifnames */
	str = blanket_nvram_safe_get(nvname);
	WBDSTRNCPY(interface_list, str, interface_list_size);
	if (find_in_list(interface_list, vif_name)) {
		WBD_INFO("%s is in NVRAM %s(%s)\n", vif_name, nvname, str);
		ret = remove_from_list(vif_name, interface_list, interface_list_size);
		if (ret == 0) {
			WBD_INFO("Removed %s and new list is %s. Set %s\n", vif_name,
				interface_list, nvname);
			nvram_set(nvname, interface_list);
			return 0;
		}
	}

	return -1;
}

/* ADD the ifname to the list */
static int
wbd_slave_add_ifname_to_list(char *vif_name, char *nvname)
{
	char interface_list[NVRAM_MAX_VALUE_LEN] = {0}, *str = NULL;
	int interface_list_size = sizeof(interface_list), ret = -1;

	/* Add interface to wlX_vifs, if not already */
	str = blanket_nvram_safe_get(nvname);
	WBDSTRNCPY(interface_list, str, interface_list_size);
	if (find_in_list(interface_list, vif_name)) {
		WBD_INFO("%s is already in NVRAM %s(%s)\n", vif_name, nvname, str);
		return ret;
	}
	ret = add_to_list(vif_name, interface_list, interface_list_size);
	if (ret == 0) {
		WBD_INFO("%s is added and new list is %s. Set %s\n", vif_name, interface_list,
			nvname);
		nvram_set(nvname, interface_list);
		ret = 0;
	}

	return ret;
}

/* Add ifname to mldx_ifnames NVRAM. This will enable MLO for that AP or STA */
static void
wbd_slave_add_ifname_to_mldxifnames(char *ifname, char *prefix, int8 mld_unit)
{
	char nvname[NVRAM_MAX_PARAM_LEN], strmld_unit[WBD_MAX_BUF_16];

	snprintf(nvname, sizeof(nvname), "mld%d_ifnames", mld_unit);
	WBD_INFO("%s: MLO should be enabled. Add %s to %s\n",
		ifname, ifname, nvname);
	wbd_slave_add_ifname_to_list(ifname, nvname);

	snprintf(strmld_unit, sizeof(strmld_unit), "%d", mld_unit);
	blanket_nvram_prefix_set(prefix, NVRAM_MLD_UNIT, strmld_unit);
}

/* Remove ifname from mldx_ifnames NVRAM. This will disable MLO for that AP or STA */
static int
wbd_slave_remove_ifname_from_mldxifnames(char *ifname)
{
	int ret = -1, mld_unit;
	char nvname[NVRAM_MAX_PARAM_LEN], *nvval;
	char prefix[IFNAMSIZ] = {0}, tmp[NVRAM_MAX_PARAM_LEN];

	snprintf(prefix, sizeof(prefix), "%s_", ifname);

	/* Now mld_unit and mldx_ifnames are matching from WBD. So, the ifname will be present in
	 * the mldx_ifnames where x is the mld_unit set for that ifname. If the mld_unit is not
	 * present then mldx_ifnames will not be there.
	 */
	nvval = nvram_get(strcat_r_s(prefix, NVRAM_MLD_UNIT, tmp, sizeof(tmp)));
	if (nvval && I5_IS_MLD_UNIT_VALID(strtol(nvval, NULL, 0))) {
		blanket_nvram_prefix_unset(prefix, NVRAM_MLD_UNIT);

		mld_unit = (int)strtol(nvval, NULL, 0);
		snprintf(nvname, sizeof(nvname), "mld%d_ifnames", mld_unit);
		wbd_slave_remove_ifname_from_list(ifname, nvname);

		ret = 0;
	}

	return ret;
}

/* Erase the NVRAMs from the BSS */
static int
wbd_slave_erase_bss(char *vif_name, int bsscfg_idx, bool is_teardown)
{
	char prefix[IFNAMSIZ] = {0};
	int ret = -1, fbt;
	char *non_map_ifnames = NULL;
	char *mode;

	snprintf(prefix, sizeof(prefix), "%s_", vif_name);

	/* read the non MAP ifnames to be retained as it is. This has the list of ifnames to be
	 * managed outside of smartmesh
	 */
	non_map_ifnames = blanket_nvram_safe_get(NVRAM_NON_MAP_IFNAMES);

	/* If STA interface dont erase */
	mode = blanket_nvram_prefix_safe_get(prefix, "mode");
	if (!strncmp(mode, "sta", sizeof("sta")) || !strncmp(mode, "wet", sizeof("wet"))) {
		/* remove STA interface from wbd_ifnames anyway regardless of status */
		wbd_slave_remove_ifname_from_list(vif_name, WBD_NVRAM_IFNAMES);
		return ret;
	}

	/* Do not erase this BSS if this ifname is present in the non map BSS ifname list */
	if (find_in_list(non_map_ifnames, vif_name)) {
		WBD_INFO("ifname %s is in list of ifnames managed outside of SmartMesh [%s]. "
			"So do not erase this BSS\n", vif_name, non_map_ifnames);
		return ret;
	}

	/* Skip BSS whose forced_inactive is set if the agent gets teardown from controller.
	 * This is the dummy BSS created on the main to be part of MLD where only aux BSS are
	 * present.
	 */
	if (is_teardown && blanket_get_config_val_int(prefix, NVRAM_FORCED_INACTIVE, 0)) {
		WBD_INFO("ifname[%s] prefix[%s] %s is 1. So do not erase this BSS\n",
			vif_name, prefix, NVRAM_FORCED_INACTIVE);
		return ret;
	}

	/* Erase FBT nvrams */
	fbt = blanket_get_config_val_int(prefix, WBD_NVRAM_FBT, WBD_FBT_NOT_DEFINED);
	if (fbt == WBD_FBT_DEF_FBT_ENABLED) {
		WBD_INFO("FBT Disabled on Agent prefix[%s]. De-InIt FBT\n", prefix);
		wbd_dap_deinit_fbt_nvram_config(prefix);
	}

	/* Disable the BSS and remove it from IEEE1905 datamodel only if we get teardown */
	if (is_teardown) {
		blanket_bss_disable(vif_name, bsscfg_idx);
		ieee1905_remove_bss(vif_name);
	}

	if (blanket_get_config_val_int(prefix, NVRAM_BSS_ENABLED, 0) != 0) {
		ret = 0;
		blanket_nvram_prefix_set(prefix, NVRAM_BSS_ENABLED, "0");
	}

	/* If it is not primary */
	if (bsscfg_idx) {
		blanket_nvram_prefix_unset(prefix, NVRAM_RADIO);
	}
	blanket_nvram_prefix_set(prefix, NVRAM_CLOSED, "0");

	blanket_nvram_prefix_unset(prefix, NVRAM_BSS_MLO_MODE);
	blanket_nvram_prefix_unset(prefix, NVRAM_EHT_BSSEHTMODE);

	blanket_nvram_prefix_set(prefix, NVRAM_FORCED_INACTIVE, "0");

	/* On primary dont remove from lan_ifnames */
	if (bsscfg_idx) {
		int i = 1;
		char nvname[NVRAM_MAX_PARAM_LEN];
		char *nvval;

		snprintf(nvname, sizeof(nvname), "lan_ifnames");
		do {
			nvval = blanket_nvram_safe_get(nvname);
			if (find_in_list(nvval, vif_name)) {
				ret = wbd_slave_remove_ifname_from_list(vif_name, nvname);
				break;
			}
			snprintf(nvname, sizeof(nvname), "lan%d_ifnames", i);
			i++;

		} while (i <= WLIFU_MAX_NO_BRIDGE);
	}
	/* Remove from wbd_ifnames */
	if (wbd_slave_remove_ifname_from_list(vif_name, WBD_NVRAM_IFNAMES) == 0) {
		ret = 0;
	}

	/* Remove from mldx_ifnames */
	if (wbd_slave_remove_ifname_from_mldxifnames(vif_name) == 0) {
		/* In case of teardown we dont do restart. But here in case of MLO, if we remove
		 * any link from MLD, restart is required
		 */
		if (is_teardown) {
			WBD_INFO("%s: Need restart because link removed\n", vif_name);
			((i5_config_type*)ieee1905_get_i5_config())->flags |=
				I5_CONFIG_FLAG_RESTART_REQUIRED;
		}
	}

	return ret;
}

/* Erase the NVRAMs from all the BSS on this interface */
static int
wbd_slave_erase_all_bss(char *ifname, bool is_teardown)
{
	int unit, idx, ret = -1;
	char prefix[IFNAMSIZ] = {0};
	char tmpvif[IFNAMSIZ] = {0};
	char *ifnames_list = NULL;

	if ((ifnames_list = ieee1905_get_all_lanifnames_list()) == NULL) {
		WBD_ERROR("lanX_ifnames are empty\n");
		goto end;
	}

	ret = osifname_to_nvifname(ifname, tmpvif, sizeof(tmpvif));
	WBD_ASSERT_ERR(WBDE_INV_IFNAME);

	ret = wbd_slave_erase_bss(tmpvif, 0, is_teardown);

	/* Get Prefix from OS specific interface name */
	blanket_get_interface_prefix(ifname, prefix, sizeof(prefix));

	/* Get Unit of Primary Interface */
	unit = blanket_get_config_val_int(prefix, NVRAM_UNIT, 0);

	/* Erase all virtual BSS */
	for (idx = 1; idx < WBD_MAX_POSSIBLE_VIRTUAL_BSS; idx++) {
		snprintf(tmpvif, sizeof(tmpvif), "wl%d.%d", unit, idx);
		if (!find_in_list(ifnames_list, tmpvif)) {
			continue;
		}
		if (wbd_slave_erase_bss(tmpvif, idx, is_teardown) == 0) {
			ret = 0;
		}
	}
	ieee1905_free_lanifnames_list();

end:
	return ret;
}

/* Convert 1905 Auth Type to akm NVRAM value */
static void
wbd_slave_1905AuthTypeToAKM(char *prefix, ieee1905_client_bssinfo_type *bss_info,
	char *akm, uint8 akm_len)
{
	int enableft = 0, fbt_generate_local = WBD_FBT_DEF_GEN_LOCAL;
	unsigned short AuthType = bss_info->AuthType;

	bzero(akm, akm_len);

	/* Check if this is fronthaul BSS and FBT is enabled on this BSS */
	if (I5_IS_BSS_FRONTHAUL(blanket_get_config_val_int(prefix, NVRAM_MAP, 0))) {
		if (WBD_FBT_DEF_FBT_ENABLED == blanket_get_config_val_int(prefix, WBD_NVRAM_FBT,
			WBD_FBT_NOT_DEFINED)) {
			enableft = 1;
		}

		/* Fetch NVRAM fbt_generate_local for this BSS */
		fbt_generate_local = blanket_get_config_val_int(prefix,
			NVRAM_FBT_GEN_LOCAL, WBD_FBT_DEF_GEN_LOCAL);
		if (!fbt_generate_local) {
			/* Send FBT config request to get peer FBT NVRAMS */
			wbd_get_ginfo()->wbd_slave->flags |= WBD_BKT_SLV_FLAGS_SEND_FBT_REQ;
		}
	}

	/* No need to handle IEEE1905_AUTH_OPEN as the akm is already empty */
	if (AuthType & IEEE1905_AUTH_WPA) {
		add_to_list("wpa", akm, akm_len);
	}
	if (AuthType & IEEE1905_AUTH_WPA2) {
		add_to_list("wpa2", akm, akm_len);
	}
	if (AuthType & IEEE1905_AUTH_WPAPSK) {
		add_to_list("psk", akm, akm_len);
	}
	if (AuthType & IEEE1905_AUTH_WPA2PSK) {
		add_to_list("psk2", akm, akm_len);
		if (enableft && !(AuthType & IEEE1905_AUTH_WPAPSK)) {
			add_to_list("psk2ft", akm, akm_len);
		}
	}
	if (bss_info->SecurityIe_Auth_Flag & IEE1905_SECURITY_IE_AUTH_FLAG_WPA2PSK_SHA256) {
		add_to_list("psk2sha256", akm, akm_len);
	}
	if (AuthType & IEEE1905_AUTH_SAE) {
		add_to_list("sae", akm, akm_len);
		if (enableft) {
			add_to_list("saeft", akm, akm_len);
		}
	}
	if (AuthType & IEEE1905_AUTH_SAE_EXT) {
		add_to_list("sae-ext", akm, akm_len);
		if (enableft) {
			add_to_list("saeft-ext", akm, akm_len);
		}
	}
	if (AuthType & IEEE1905_AUTH_DPP) {
		add_to_list("dpp", akm, akm_len);
	}

	if (AuthType == IEEE1905_AUTH_INVALID) {
		if (bss_info->SecurityIe_Auth_Flag & IEE1905_SECURITY_IE_AUTH_FLAG_OWE) {
			add_to_list("owe", akm, akm_len);
		}
	}
}

/* Make dedicated backhaul bss hidden. Note: Use this only if the controller is from different
 * vendor
 */
static int
wbd_slave_make_bh_bss_hidden(char *ifname, char *prefix, ieee1905_client_bssinfo_type *bss)
{
	int ret = -1, closed, map_bh_open, new_closed;

	/* For dedicated backhaul BSS, n/w type should be closed.
	 * Which makes sure AP does not advertise its ssid in beacon and
	 * Only directed prob resp will be having the actual ssid.
	 */
	if (I5_IS_BSS_BACKHAUL(bss->map_flag) && !I5_IS_BSS_FRONTHAUL(bss->map_flag)) {
		map_bh_open = blanket_get_config_val_int(NULL, NVRAM_MAP_BH_OPEN, 0);
		closed = blanket_get_config_val_int(prefix, NVRAM_CLOSED, 0);

		/* If the "map_bh_open" is not set(i.e make backhaul hidden) then closed NVRAM
		 * should be set to 1. Else, closed NVRAM should be set to 0.
		 */
		new_closed = (map_bh_open == 0) ? 1 : 0;

		if (closed != new_closed) {
			(void)wbd_slave_update_ssid_advertisement(ifname, prefix, new_closed);
			WBD_INFO("%s is %d and %s%s is %d. So, set %s%s=%d\n",
				NVRAM_MAP_BH_OPEN, map_bh_open, prefix, NVRAM_CLOSED,
				closed, prefix, NVRAM_CLOSED, new_closed);
			ret = 0;
		}
	}

	return ret;
}

/* Check whether SSID and IFR present in the Agent AP MLD configuration and if present check whether
 * it is not pseudo MLO
 */
static bool
wbd_slave_is_mlo_possible_for_ifr_and_ssid(ieee1905_glist_t *agent_ap_mld_conf,
	ieee1905_ssid_type *ssid, unsigned char *ifr_mac, i5_agent_ap_mld_conf_t **out_agent_ap_mld)
{
	i5_agent_ap_mld_conf_t *agent_ap_mld;

	if (i5DmFindAPMLDAndRUIDInApMLDConfForSSIDAndRUID(agent_ap_mld_conf, ssid, ifr_mac,
		&agent_ap_mld, NULL)) {

		if (out_agent_ap_mld) {
			*out_agent_ap_mld = agent_ap_mld;
		}

		/* Do not set MLO NVRAMs in case of pseudo MLO */
		if (!I5_IS_AGENT_AP_MLD_PSEUDO_MLO(agent_ap_mld)) {
			return TRUE;
		}
	}

	return FALSE;
}

/* If the SSID and RUID pair is part of MLD, add ifname to the mldx_ifnames NVRAM */
static void
wbd_slave_set_mldx_ifnames(char *ifname, ieee1905_client_bssinfo_type *bss,
	i5_dm_interface_type *i5_ifr, int8 *mld_unit, int subunit, ieee1905_policy_config *policy,
	int *is_pseudo)
{
	char prefix[IFNAMSIZ];
	i5_agent_ap_mld_conf_t *agent_ap_mld = NULL;

	snprintf(prefix, sizeof(prefix), "%s_", ifname);

	if (!wbd_slave_is_mlo_possible_for_ifr_and_ssid(&policy->agent_ap_mld_conf, &bss->ssid,
		i5_ifr->InterfaceId, &agent_ap_mld)) {
		/* If the Agent AP MLD configuration is not present for a particular SSID and RUID,
		 * that means the MLO has to be disabled. So, set bss_mlo_mode NVRAM to 0 which
		 * removes ML IE and set eht_bssehtmode NVRAM to 0 which doesn't send EHT IE.
		 * Check vendor-specific flags first to override map_mlo_eht_mode NVRAM.
		 */
		if (!agent_ap_mld) {
			bool enable_mlo = FALSE, enable_eht = FALSE;

			/* Check if vendor-specific MLO/EHT flags are valid */
			if (IS_MAP_BSSINFO_VS_MLO_EHT_VALID(bss->flags)) {
				/* Valid flag is set, use vendor-specific flags */
				enable_mlo = (IS_MAP_BSSINFO_VS_BSS_MLO_ENABLED(bss->flags) ?
					TRUE : FALSE);
				enable_eht = (IS_MAP_BSSINFO_VS_BSS_EHT_ENABLED(bss->flags) ?
					TRUE : FALSE);
			} else {
				wbd_info_t *info = wbd_get_ginfo();

				/* Use map_mlo_eht_mode NVRAM (backward compatible) */
				enable_mlo =
					(WBD_IS_BKT_SLV_ENB_BSS_MLO_MODE(info->wbd_slave->flags) ?
					TRUE : FALSE);
				enable_eht =
					(WBD_IS_BKT_SLV_ENB_BSS_EHT_MODE(info->wbd_slave->flags) ?
					TRUE : FALSE);
			}

			if (!enable_mlo) {
				WBD_INFO("nvram set %s%s=0\n", prefix, NVRAM_BSS_MLO_MODE);
				blanket_nvram_prefix_set(prefix, NVRAM_BSS_MLO_MODE, "0");
			}
			if (!enable_eht) {
				WBD_INFO("nvram set %s%s=0\n", prefix, NVRAM_EHT_BSSEHTMODE);
				blanket_nvram_prefix_set(prefix, NVRAM_EHT_BSSEHTMODE, "0");
			}
		} else {
			*is_pseudo = 1;
		}
		*mld_unit = -1;

		(void)wbd_slave_remove_ifname_from_mldxifnames(ifname);

		return;
	}

	if (I5_IFR_IS_MAIN_LINK(i5_ifr)) {
		WBD_INFO("Main link [%s] subunit[%d]\n", ifname, subunit);
		*mld_unit = subunit;
		wbd_slave_add_ssid_in_ssid_mldunit_map(&bss->ssid, (*mld_unit));
	}

	/* Remove the ifname from mldx_ifnames, it can be present in any of the mld0..n_ifnames
	 * For ex: if the first BSS is present only in 6G(wl0) and 5G(wl1), then the first BSS in
	 * 2G(wl2) will be configured with mld_unit 1 that means, wl2 should be present in
	 * mld1_ifnames and it has to be removed from mld0_ifnames
	 */
	(void)wbd_slave_remove_ifname_from_mldxifnames(ifname);

	/* set mldx_ifnames and wlx.y_mld_unit */
	if ((*mld_unit) != -1) {
		wbd_slave_add_ifname_to_mldxifnames(ifname, prefix, (*mld_unit));
	}
}

/* Aplly the basic AP settings needed like ssid, key etc... */
static void
wbd_slave_apply_basic_ap_nvrams(char *prefix, ieee1905_client_bssinfo_type *bss)
{
	char akm[WBD_MAX_BUF_64], crypto[WBD_MAX_BUF_16];
	int mrsno = 0;

	blanket_nvram_prefix_set(prefix, NVRAM_MODE, "ap");

	blanket_nvram_prefix_set(prefix, NVRAM_RADIO, "1");

	blanket_nvram_prefix_set(prefix, NVRAM_SSID, (const char*)bss->ssid.SSID);
	blanket_nvram_prefix_set(prefix, NVRAM_WPA_PSK, (const char*)bss->NetworkKey.key);

	wbd_slave_1905AuthTypeToAKM(prefix, bss, akm, sizeof(akm));
	blanket_nvram_prefix_set(prefix, NVRAM_AKM, akm);

	ieee1905_1905EncrToCrypto(bss->EncryptType, crypto, sizeof(crypto));
	blanket_nvram_prefix_set(prefix, NVRAM_CRYPTO, crypto);

	mrsno = IS_MAP_BSSINFO_MRSNO_ENAB(bss->flags) ? 1 : 0;
	blanket_nvram_prefix_setint(prefix, NVRAM_MRSNO, mrsno);

	/* Set DPP related NVRAMS */
	if (bss->AuthType & IEEE1905_AUTH_DPP) {
		blanket_nvram_prefix_set(prefix, NVRAM_DPP_CONNECTOR,
			(const char*)bss->dpp_connector);
		blanket_nvram_prefix_set(prefix, NVRAM_DPP_CSIGN, (const char*)bss->dpp_csign);
		/* Netaccess key is the protocol key which should be the one used for backhaul
		 * connection. Becuase, whatever we receivee it in DPP connector is just the public
		 * key but we should store the private key also So, setting the netaccess key
		 * received for 1905 connector from configurator while doing onboarding
		 */
		blanket_nvram_prefix_set(prefix, NVRAM_DPP_NETACCESS_KEY,
			blanket_nvram_prefix_safe_get(WBD_HS_MAP_AGENT_PREFIX,
			NVRAM_DPP_NETACCESS_KEY));
	}

	WBD_INFO("prefix[%s] ssid[%s] key[%s] AuthType[%x] akm[%s] EncryptType[%x] crypto[%s] "
		"MRSNO[%d]\n",
		prefix, bss->ssid.SSID, bss->NetworkKey.key, bss->AuthType, akm, bss->EncryptType,
		crypto, mrsno);
}

#ifdef WLHOSTFBT
/* Set default nvrams and Enable/Disable FBT on this BSS */
static void
wbd_slave_apply_default_ap_nvrams_fbt(char *ifname, char *prefix,
	ieee1905_client_bssinfo_type *bss, i5_dm_bss_type *i5_bss, int basic_fbt)
{
	int fbt_enabled = WBD_FBT_DEF_FBT_DISABLED;
	struct ether_addr bssid;
	unsigned char map = 0;
	char r0kh_id[WBD_FBT_R0KH_ID_LEN] = {0}, r0kh_key[WBD_FBT_KH_KEY_LEN] = {0};
	char r1kh_id[WBD_FBT_R0KH_ID_LEN] = {0};
	char nvval[WBD_MAX_BUF_16] = {0}, strmdid[WBD_MAX_BUF_16] = {0};
	char strftcappolicy[WBD_MAX_BUF_16] = {0}, strreassocinterval[WBD_MAX_BUF_16] = {0};
	wbd_info_t *info = wbd_get_ginfo();
	WBD_ENTER();

	bzero(&bssid, sizeof(bssid));
	/* If Agent wants to Disable FBT, Disable FBT */
	if (info->wbd_slave->wbd_fbt_agt == WBD_FBT_DEF_FBT_DISABLED) {
		if (wbd_is_fbt_nvram_enabled(prefix) == WBD_FBT_DEF_FBT_ENABLED) {
			WBD_INFO("FBT Disabled on Agent prefix[%s]. De-InIt FBT\n", prefix);
			wbd_dap_deinit_fbt_nvram_config(prefix);
		}
		goto end;
	}

	/* DONT Apply, If NO FBT Data in M2.
	 * Older controllers may not send FBT TLV in M2 but will send FBT data later.
	 */
	if (!IS_MAP_BSSINFO_BRCM_VS_FBT_TLV_RCVD(bss->flags)) {
		goto end;
	}

	/* If Controller sent MDID=0 in M2, Controller wants to disable FBT.
	 * Access MDID only when FBT TLV is present in M2.
	 */
	if (!bss->fbt_info.mdid) {
		if (wbd_is_fbt_nvram_enabled(prefix) == WBD_FBT_DEF_FBT_ENABLED) {
			WBD_INFO("FBT Disabled by Controller (MDID=0) prefix[%s]. "
				"De-InIt FBT\n", prefix);
			wbd_dap_deinit_fbt_nvram_config(prefix);
		}
		goto end;
	}

	/* [6] Set NVRAM FBT_MDID for this BSS */
	snprintf(strmdid, sizeof(strmdid), "%d", bss->fbt_info.mdid);
	blanket_nvram_prefix_set(prefix, NVRAM_FBT_MDID, strmdid);

	/* [7] Set NVRAM FBTOVERDS for this BSS */
	snprintf(strftcappolicy, sizeof(strftcappolicy), "%d",
		(bss->fbt_info.ft_cap_policy & FBT_MDID_CAP_OVERDS));
	blanket_nvram_prefix_set(prefix, NVRAM_FBT_OVERDS, strftcappolicy);

	/* [8] Set NVRAM FBT_REASSOC_TIME for this BSS */
	snprintf(strreassocinterval, sizeof(strreassocinterval), "%d",
		bss->fbt_info.tie_reassoc_interval);
	blanket_nvram_prefix_set(prefix, NVRAM_FBT_REASSOC_TIME, strreassocinterval);

	if (basic_fbt) {
		goto end;
	}

	/* Get the BSSID/MAC of the BSS */
	if (!wbd_ether_atoe(blanket_nvram_prefix_safe_get(prefix, NVRAM_HWADDR), &bssid)) {
		WBD_WARNING("%s\n", wbderrorstr(WBDE_INV_MAC));
		goto end;
	}

	/* Get IEEE1905_MAP_FLAG_XXX flag value for this BSS */
	map = wbd_get_map_flags(prefix);

	/* Loop for below activity, only for Fronthaul BSS */
	if (!I5_IS_BSS_FRONTHAUL(map)) {
		goto end;
	}

	/* If FBT not possible on this BSS, go for next */
	if (!wbd_is_fbt_possible(prefix)) {
		goto end;
	}

	/* Set Self_NVRAMs : the NVRAMs required for FBT for Self AP */

	/* [1] Set NVRAM WBD_FBT for this BSS */
	fbt_enabled = WBD_FBT_DEF_FBT_ENABLED;
	snprintf(nvval, sizeof(nvval), "%d", fbt_enabled);
	blanket_nvram_prefix_set(prefix, WBD_NVRAM_FBT, nvval);
	wbd_enable_fbt(prefix);

	/* [2] Set NVRAM FBT_AP for this BSS */
	snprintf(nvval, sizeof(nvval), "%d", WBD_FBT_DEF_AP);
	blanket_nvram_prefix_set(prefix, NVRAM_FBT_AP, nvval);

	/* [3] Get/Generate & Set R0KH_ID for this BSS */
	wbd_get_r0khid(prefix, r0kh_id, sizeof(r0kh_id), 0);
	blanket_nvram_prefix_set(prefix, NVRAM_FBT_R0KH_ID, r0kh_id);

	/* [4] Get/Generate & Set R0KH_KEY for this BSS */
	wbd_get_r0khkey(prefix, r0kh_key, sizeof(r0kh_key), 0);
	blanket_nvram_prefix_set(prefix, NVRAM_FBT_R0KH_KEY, r0kh_key);

	/* [5] Get/Generate & Set R1KH_ID for this BSS */
	wbd_get_r1khid(prefix, r1kh_id, sizeof(r1kh_id), 0);
	blanket_nvram_prefix_set(prefix, NVRAM_FBT_R1KH_ID, r1kh_id);

	if (i5_bss) {
		WBD_INFO("Need to update the FBT AKMs and IOVARs\n");
		if (hapd_fbt_enabled(i5_bss->ifname)) {
			wbd_slave_update_akm_with_fbt_per_bss(i5_bss);
			wbd_slave_update_bss_config_to_hostapd();
		}
		wbd_slave_apply_fbt_iovars_per_bss(i5_bss);
	}

end:
	WBD_INFO("FBT %s for prefix[%s] BSS["MACF"] R0KH_ID[%s] R0KH_Key[%s] mdid[%s]"
		"ftcappolicy[%s] eassocinterval[%s]\n",
		(fbt_enabled == WBD_FBT_DEF_FBT_ENABLED) ?" Enabled" : "Disabled",
		prefix, ETHER_TO_MACF(bssid), r0kh_id, r0kh_key, strmdid,
		strftcappolicy, strreassocinterval);

	WBD_EXIT();
}
#endif /* WLHOSTFBT */

/* Aplly the default settings needed like ssid, key etc... */
static void
wbd_slave_apply_default_ap_nvrams(char *ifname, char *prefix, ieee1905_client_bssinfo_type *bss,
	i5_dm_bss_type *i5_bss)
{
	char strmap[WBD_MAX_BUF_16];
	char strisolate[WBD_MAX_BUF_16] = {0};

	snprintf(strmap, sizeof(strmap), "%d", bss->map_flag);
	blanket_nvram_prefix_set(prefix, NVRAM_MAP, strmap);

	/* Set default nvrams and Enable/Disable FBT on this BSS */
	wbd_slave_apply_default_ap_nvrams_fbt(ifname, prefix, bss, i5_bss, FALSE);
	wbd_slave_apply_basic_ap_nvrams(prefix, bss);

	blanket_nvram_prefix_set(prefix, NVRAM_WPS_MODE, "enabled");

	if (!bss->disabled) {
		blanket_nvram_prefix_set(prefix, NVRAM_BSS_ENABLED, "1");
	} else {
		blanket_nvram_prefix_set(prefix, NVRAM_BSS_ENABLED, "0");
	}

	blanket_nvram_prefix_set(NULL, NVRAM_LAN_WPS_OOB, "disabled");

	if (IS_MAP_BSSINFO_BRCM_VS_TLV_RCVD(bss->flags)) {
		(void)wbd_slave_update_ssid_advertisement(ifname, prefix, bss->Closed);
		snprintf(strisolate, sizeof(strisolate), "%d", bss->isolate);
		blanket_nvram_prefix_set(prefix, NVRAM_ISOLATE, strisolate);
	} else {
		/* Make dedicated backhaul hidden if the controller is from different vendor */
		(void)wbd_slave_make_bh_bss_hidden(ifname, prefix, bss);
	}

	blanket_nvram_prefix_setint(prefix, WBD_NVRAM_MAP_BSS_INDEX, bss->bssidx);

	WBD_INFO("prefix[%s] map[%s] flags[%x] Closed[%d] %s disabled[%d]\n",
		prefix, strmap, bss->flags, bss->Closed,
		IS_MAP_BSSINFO_BRCM_VS_FBT_TLV_RCVD(bss->flags) ? "MDID in M2" : "MDID NOT in M2",
		bss->disabled);
}

/* Function to handle WPS Backhaul BSS SSID change without restart */
static void
wbd_slave_update_wps_bh_ssid(i5_dm_bss_type *i5_bss, FILE *fp)
{
	char tmp[WBD_MAX_BUF_256] = {0};
	char cmd[WBD_MAX_BUF_512] = {0};
	char *strptr;

	strptr = blanket_nvram_prefix_safe_get(NULL, NVRAM_MAP_BH_SSID);
	if (strptr[0] == '\0') {
		WBD_ERROR("No bakchaul BSS in Self Device\n");
		return;
	}
	if (fp) {
		bzero(tmp, sizeof(tmp));
		snprintf(tmp, sizeof(tmp), "\"%s\"", strptr);
		wbd_slave_fill_param_to_config_file(fp, "multi_ap_backhaul_ssid", tmp, "");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set "
			"multi_ap_backhaul_ssid \\\"%s\\\"", i5_bss->ifname, strptr);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}
}

/* Function to handle SSID change without restart */
static void
wbd_slave_update_ssid(i5_dm_bss_type *i5_bss, ieee1905_ssid_type *ssid)
{
	char cmd[WBD_MAX_BUF_512] = {0};
	char ssidbuf[SSID_FMT_BUF_LEN] = "";
	i5_dm_device_type *self_dev = i5DmGetSelfDevice();

	wbd_wl_format_ssid(ssidbuf, sizeof(ssidbuf), ssid->SSID, ssid->SSID_len);
	snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s -- set ssid \"%s\"",
		i5_bss->ifname, ssidbuf);
	WBD_INFO("%s\n", cmd);
	system(cmd);

	i5_bss->ssid.SSID_len = ssid->SSID_len;
	memcpy(i5_bss->ssid.SSID, ssid->SSID, ssid->SSID_len);
	self_dev->hasChanged++;
}

/* Function to get the security details for hostapd.
 * Returns 0 if success, -1 if failure.
 */
static int
wbd_slave_get_security_details(char *ifname, int *akm, int mrsno, wbd_rsn_mode_t rsn_mode)
{
	/* If MRSNO is disabled rsn_mode should not be set. If set, return error.
	 * If MRSNO is enabled then it will directly call hapd_wpasupp_get_security_details_mrsno
	 */
	if (!mrsno && ((rsn_mode == WBD_RSN_MODE_RSNO) || (rsn_mode == WBD_RSN_MODE_RSNOP))) {
		return -1;
	}

	hapd_wpasupp_get_security_details_mrsno(ifname, akm, mrsno, (rsn_mode == WBD_RSN_MODE_RSNO),
		(rsn_mode == WBD_RSN_MODE_RSNOP));
	if (*akm == HAPD_AKM_OPEN) {
		return -1;
	}

	return 0;
}

/* Function to get the key management details for hostapd.
 * Returns 0 if success, -1 if failure.
 */
static int
wbd_slave_get_key_mgmt(char *ifname, char *key_mgmt, bool fbt_enabled, int *akm,
	int mrsno, wbd_rsn_mode_t rsn_mode)
{
	if (wbd_slave_get_security_details(ifname, akm, mrsno, rsn_mode) == -1) {
		return -1;
	}

	hapd_wpasupp_get_key_mgmt(ifname, fbt_enabled, *akm, key_mgmt);

	return 0;
}

/* Function to get the mfp for hostapd.
 * Returns -1 if failure else MFP value.
 */
static int
wbd_slave_get_mfp(int akm, bool is_band_6g, int mrsno, wbd_rsn_mode_t rsn_mode, bool mbo,
	int nv_mfp)
{
	if (!mrsno && ((rsn_mode == WBD_RSN_MODE_RSNO) || (rsn_mode == WBD_RSN_MODE_RSNOP))) {
		return -1;
	}

	return wl_wlif_find_out_mfp_cap_mrsno(akm, nv_mfp, mrsno, (rsn_mode == WBD_RSN_MODE_RSNO),
		(rsn_mode == WBD_RSN_MODE_RSNOP), is_band_6g, mbo);
}

/* Function to update WPA key management and pairwise cipher.
 * Returns the akm value.
 */
static int
wbd_slave_update_wpa_key_mgmt_pairwise(i5_dm_bss_type *i5_bss, FILE *fp, int mrsno,
	bool fbt_enabled)
{
	char cmd[WBD_MAX_BUF_512] = {0}, str_int[WBD_MAX_BUF_32] = {0};
	char tmp[WBD_MAX_BUF_256] = {0};
	int akm = HAPD_AKM_OPEN, wpa = 0;
	int key_mgmt_ret = 0;
	WBD_ENTER();

	key_mgmt_ret = wbd_slave_get_key_mgmt(i5_bss->ifname, tmp, fbt_enabled,
		&akm, mrsno, WBD_RSN_MODE_RSNE);

	wpa = wbd_slave_conv_akm_to_wpa(i5_bss->prefix, akm);
	if (fp) {
		snprintf(str_int, sizeof(str_int), "%d", wpa);
		wbd_slave_fill_param_to_config_file(fp, "wpa", str_int, "0");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set wpa %d", i5_bss->ifname, wpa);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	WBD_INFO("%s: akm[0x%x] converted to key_mgmt[%s]\n", i5_bss->ifname, akm, tmp);

	if (key_mgmt_ret != 0) {
		goto end;
	}

	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "wpa_key_mgmt", tmp, "WPA-PSK");
		if (mrsno) {
			wbd_slave_fill_param_to_config_file(fp, "wpa_pairwise", "CCMP", "CCMP");
		} else {
			bzero(tmp, sizeof(tmp));
			hapd_wpasupp_fill_pairwise(i5_bss->ifname, NVRAM_CRYPTO, tmp, sizeof(tmp));
			wbd_slave_fill_param_to_config_file(fp, "wpa_pairwise", tmp, "CCMP");
		}
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set wpa_key_mgmt \"%s\"",
			i5_bss->ifname, tmp);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

end:
	WBD_EXIT();

	return akm;
}

/* Function to update MFP.
 * Returns the mfp value.
 */
static int
wbd_slave_update_mfp(i5_dm_bss_type *i5_bss, i5_dm_interface_type *parent_ifr,
	FILE *fp, int akm, int mrsno, int mbo, int nv_mfp)
{
	char cmd[WBD_MAX_BUF_256] = {0}, str_int[WBD_MAX_BUF_32] = {0};
	int mfp = 0, cur_mfp = 0;
	bool is_band_6g;

	is_band_6g = (parent_ifr->band & BAND_6G) ? TRUE : FALSE;

	mfp = wbd_slave_get_mfp(akm, is_band_6g, mrsno, WBD_RSN_MODE_RSNE, mbo, nv_mfp);
	if (mfp < 0) {
		WBD_ERROR("Wrong AKM[%d] setting for %s\n", akm, i5_bss->ifname);
		return mfp;
	}

	if (fp) {
		snprintf(str_int, sizeof(str_int), "%d", mfp);
		wbd_slave_fill_param_to_config_file(fp, "ieee80211w", str_int, "0");
	} else {
		blanket_iovar_getint(i5_bss->ifname, "mfp", &cur_mfp);
		if (mfp != cur_mfp) {
			WBD_INFO("MFP not matching for BSS[%s] cur[%d] new[%d]\n",
				i5_bss->ifname, cur_mfp, mfp);
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set ieee80211w %d",
				i5_bss->ifname, mfp);
			WBD_INFO("%s\n", cmd);
			system(cmd);
		} else {
			WBD_DEBUG("No change in MFP[%d] for BSS[%s]\n", mfp, i5_bss->ifname);
		}
	}

	return mfp;
}

/* Function to update group management cipher. */
static void
wbd_slave_update_group_mgmt_cipher(i5_dm_bss_type *i5_bss, FILE *fp, int akm)
{
	bool is_gcmp = wl_wlif_get_chip_cap(i5_bss->ifname, "gcmp");
	char tmp[WBD_MAX_BUF_128] = {0}, cmd[WBD_MAX_BUF_256] = {0};;

	if (is_gcmp && (akm & (HAPD_AKM_WPA3_SAE | HAPD_AKM_WPA3_SAE_EXT)) &&
		nvram_match(strcat_r_s(i5_bss->prefix, NVRAM_CRYPTO, tmp, sizeof(tmp)),
			"gcmp256")) {
		if (fp) {
			wbd_slave_fill_param_to_config_file(fp, "group_mgmt_cipher",
				"BIP-GMAC-256", "");
		} else {
			snprintf(cmd, sizeof(cmd),
				"hostapd_cli -i %s set group_mgmt_cipher \"BIP-GMAC-256\"",
				i5_bss->ifname);
			WBD_INFO("%s\n", cmd);
			system(cmd);
		}
	} else {
		if (fp) {
			wbd_slave_fill_param_to_config_file(fp, "group_mgmt_cipher",
				"AES-128-CMAC", "");
		} else {
			snprintf(cmd, sizeof(cmd),
				"hostapd_cli -i %s set group_mgmt_cipher \"AES-128-CMAC\"",
				i5_bss->ifname);
			WBD_INFO("%s\n", cmd);
			system(cmd);
		}
	}
}

/* Function to update RSNE Override key management.
 * Returns the akm value.
 */
static int
wbd_slave_update_rsn_override(i5_dm_bss_type *i5_bss, i5_dm_interface_type *parent_ifr,
	FILE *fp, int mrsno, bool fbt_enabled, bool mbo, int nv_mfp)
{
	char cmd[WBD_MAX_BUF_512] = {0}, str_int[WBD_MAX_BUF_32] = {0};
	char tmp[WBD_MAX_BUF_256] = {0};
	int mfp, key_mgmt_ret = 0, akm = HAPD_AKM_OPEN;
	bool is_band_6g;
	WBD_ENTER();

	/* If MRSNO is not enabled, then set the rsn_override_key_mgmt and rsn_override_mfp
	 * to empty. Set only to hostapd CLI.
	 */
	if (!mrsno && !fp) {
		snprintf(cmd, sizeof(cmd),
			"hostapd_cli -i %s set rsn_override_key_mgmt \"\"",
			i5_bss->ifname);
		WBD_INFO("%s\n", cmd);
		system(cmd);
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set rsn_override_mfp 0",
			i5_bss->ifname);
		WBD_INFO("%s\n", cmd);
		system(cmd);
		goto end;
	}

	key_mgmt_ret = wbd_slave_get_key_mgmt(i5_bss->ifname, tmp,
		fbt_enabled, &akm, mrsno, WBD_RSN_MODE_RSNO);
	if (key_mgmt_ret != 0) {
		goto end;
	}

	is_band_6g = (parent_ifr->band & BAND_6G) ? TRUE : FALSE;

	/* Get RSNE Override mfp */
	mfp = wbd_slave_get_mfp(akm, is_band_6g, mrsno, WBD_RSN_MODE_RSNO, mbo, nv_mfp);

	if (fp) {
		wbd_slave_fill_param_to_config_file(fp,
			"rsn_override_key_mgmt", tmp, "SAE");
		wbd_slave_fill_param_to_config_file(fp,
			"rsn_override_pairwise", "CCMP", "CCMP");
		/* Set RSNE Override mfp */
		if (mfp >= 0) {
			snprintf(str_int, sizeof(str_int), "%d", mfp);
			wbd_slave_fill_param_to_config_file(fp,
				"rsn_override_mfp", str_int, "0");
		}
	} else {
		snprintf(cmd, sizeof(cmd),
			"hostapd_cli -i %s set rsn_override_key_mgmt \"%s\"",
			i5_bss->ifname, tmp);
		WBD_INFO("%s\n", cmd);
		system(cmd);

		/* Set RSNE Override mfp */
		if (mfp >= 0) {
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set "
				"rsn_override_mfp %d", i5_bss->ifname, mfp);
			WBD_INFO("%s\n", cmd);
			system(cmd);
		}
	}

end:
	WBD_EXIT();
	return akm;
}

/* Function to update RSNE Override 2 key management.
 * Returns the akm value.
 */
static int
wbd_slave_update_rsn_override_2(i5_dm_bss_type *i5_bss, i5_dm_interface_type *parent_ifr,
	FILE *fp, int mrsno, bool fbt_enabled, bool mbo, int nv_mfp)
{
	char cmd[WBD_MAX_BUF_512] = {0}, str_int[WBD_MAX_BUF_32] = {0};
	char tmp[WBD_MAX_BUF_256] = {0};
	int mfp, key_mgmt_ret = 0, akm = HAPD_AKM_OPEN;
	bool is_band_6g;
	WBD_ENTER();

	/* If MRSNO is not enabled, then set the rsn_override_key_mgmt_2 and rsn_override_mfp_2 to 0
	 * Set only to hostapd CLI.
	 */
	if (!mrsno && !fp) {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set rsn_override_mfp_2 0",
			i5_bss->ifname);
		WBD_INFO("%s\n", cmd);
		system(cmd);
		snprintf(cmd, sizeof(cmd),
			"hostapd_cli -i %s set rsn_override_key_mgmt_2 \"\"",
			i5_bss->ifname);
		WBD_INFO("%s\n", cmd);
		system(cmd);
		goto end;
	}

	key_mgmt_ret = wbd_slave_get_key_mgmt(i5_bss->ifname, tmp, fbt_enabled,
		&akm, mrsno, WBD_RSN_MODE_RSNOP);
	if (key_mgmt_ret != 0) {
		goto end;
	}

	is_band_6g = (parent_ifr->band & BAND_6G) ? TRUE : FALSE;

	/* Get RSNE Override 2 mfp */
	mfp = wbd_slave_get_mfp(akm, is_band_6g, mrsno, WBD_RSN_MODE_RSNOP, mbo, nv_mfp);

	if (fp) {
		wbd_slave_fill_param_to_config_file(fp,
			"rsn_override_key_mgmt_2", tmp, "SAE-EXT");
		wbd_slave_fill_param_to_config_file(fp,
			"rsn_override_pairwise_2", "GCMP-256", "GCMP-256");

		if (mfp >= 0) {
			snprintf(str_int, sizeof(str_int), "%d", mfp);
			wbd_slave_fill_param_to_config_file(fp,
				"rsn_override_mfp_2", str_int, "0");
		}
	} else {
		snprintf(cmd, sizeof(cmd),
			"hostapd_cli -i %s set rsn_override_key_mgmt_2 \"%s\"",
			i5_bss->ifname, tmp);
		WBD_INFO("%s\n", cmd);
		system(cmd);

		/* Set RSNE Override 2 mfp */
		if (mfp >= 0) {
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set "
				"rsn_override_mfp_2 %d", i5_bss->ifname, mfp);
			WBD_INFO("%s\n", cmd);
			system(cmd);
		}
	}

end:
	WBD_EXIT();
	return akm;
}

/* Function to set the akm and mfp to hostapd. If fp is NULL, it will be set to hostapd CLI.
 * Else, it will be set to hostapd config file.
 * To hostapd config file fill cipher settings also. To hostapd CLI, it will be set from
 * wbd_slave_update_crypto which gets called directly.
 */
static int
wbd_slave_set_akm_and_mfp_to_hostapd(i5_dm_bss_type *i5_bss, i5_dm_interface_type *parent_ifr,
	FILE *fp, int *out_akm)
{
	int akm, akm_rsno, akm_rsnop, mfp;
	bool fbt_enabled;
	int mrsno = 0, nv_mfp;
	bool mbo;
	int ret = 1;

	WBD_ENTER();

	akm = akm_rsno = akm_rsnop = HAPD_AKM_OPEN;
	mrsno = blanket_get_config_val_int(i5_bss->prefix, NVRAM_MRSNO, 0);

	fbt_enabled = hapd_fbt_enabled(i5_bss->ifname);
	akm = wbd_slave_update_wpa_key_mgmt_pairwise(i5_bss, fp, mrsno, fbt_enabled);
	if (akm == HAPD_AKM_OPEN) {
		goto end;
	}

	nv_mfp = blanket_get_config_val_int(i5_bss->prefix, NVRAM_MFP, 0);
	mbo = blanket_is_mbo_enabled(i5_bss->ifname, i5_bss->prefix);

	mfp = wbd_slave_update_mfp(i5_bss, parent_ifr, fp, akm, mrsno, mbo, nv_mfp);
	if (mfp < 0) {
		ret = 0;
		goto end;
	}

	/* Group Management Cipher only to the hostapd config file. To hostapd CLI, it will be
	 * set from wbd_slave_update_crypto.
	 */
	if (mfp && fp) {
		wbd_slave_update_group_mgmt_cipher(i5_bss, fp, akm);
	}

	/* Set RSNE Override key_mgmt. For 6G, rsn_override_key_mgmt setting is not required. */
	if (!(parent_ifr->band & BAND_6G)) {
		akm_rsno = wbd_slave_update_rsn_override(i5_bss, parent_ifr, fp, mrsno, fbt_enabled,
			mbo, nv_mfp);
	}

	/* Set RSNE Override 2 key_mgmt */
	akm_rsnop = wbd_slave_update_rsn_override_2(i5_bss, parent_ifr, fp, mrsno, fbt_enabled,
		mbo, nv_mfp);

end:
	if (out_akm) {
		*out_akm = akm | akm_rsno | akm_rsnop;
	}

	WBD_EXIT();
	return ret;
}

/* Function to update the akm to hostapd */
static int
wbd_slave_update_akm(i5_dm_bss_type *i5_bss)
{
	return wbd_slave_set_akm_and_mfp_to_hostapd(i5_bss, I5_IFR_FROM_BSS(i5_bss), NULL, NULL);
}

/* Function to handle WPS Backhaul BSS wpa_psk change without restart */
static void
wbd_slave_update_wps_bh_wpa_psk(i5_dm_bss_type *i5_bss, FILE *fp)
{
	char cmd[WBD_MAX_BUF_512] = {0};
	char *strptr;

	strptr = blanket_nvram_prefix_safe_get(NULL, NVRAM_MAP_BH_PASSPHRASE);
	if (strptr[0] == '\0') {
		WBD_ERROR("No bakchaul BSS in Self Device\n");
		return;
	}
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "multi_ap_backhaul_wpa_passphrase",
			strptr, "");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set "
			"multi_ap_backhaul_wpa_passphrase \"%s\"", i5_bss->ifname, strptr);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}
}

/* Function to update the wpa_passphrase and sae_password */
static void
wbd_slave_update_wpa_psk(i5_dm_bss_type *i5_bss, ieee1905_network_key_type *NetworkKey)
{
	char cmd[WBD_MAX_BUF_512] = {0};
	char keybuf[WBD_MAX_BUF_256] = {0};

	wbd_wl_format_psk(keybuf, sizeof(keybuf), NetworkKey->key, NetworkKey->key_len);
	snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set wpa_passphrase \"%s\"",
		i5_bss->ifname, keybuf);
	WBD_INFO("%s\n", cmd);
	system(cmd);

	snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set sae_password \"%s\"",
		i5_bss->ifname, keybuf);
	WBD_INFO("%s\n", cmd);
	system(cmd);

	snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s pmksa_flush", i5_bss->ifname);
	WBD_INFO("%s\n", cmd);
	system(cmd);
}

/* Function to update the crypto settings to hostapd */
static void
wbd_slave_update_crypto(i5_dm_bss_type *i5_bss)
{
	char crypto[WBD_MAX_BUF_256] = {0};
	char cmd[WBD_MAX_BUF_512] = {0};
	int mrsno = 0, akm;

	mrsno = blanket_get_config_val_int(i5_bss->prefix, NVRAM_MRSNO, 0);

	if (wbd_slave_get_security_details(i5_bss->ifname, &akm, mrsno, WBD_RSN_MODE_RSNE) == -1) {
		return;
	}

	if (mrsno) {
		snprintf(crypto, sizeof(crypto), "%s", HAPD_CIPHER_SUITE_CCMP);
	} else {
		hapd_wpasupp_fill_pairwise(i5_bss->ifname, NVRAM_CRYPTO, crypto, sizeof(crypto));
	}

	snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set wpa_pairwise \"%s\"",
		i5_bss->ifname, crypto);
	WBD_INFO("%s\n", cmd);
	system(cmd);

	snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set rsn_pairwise \"%s\"",
		i5_bss->ifname, crypto);
	WBD_INFO("%s\n", cmd);
	system(cmd);

	wbd_slave_update_group_mgmt_cipher(i5_bss, NULL, akm);

	/* If MRSNO is not enabled, then set the rsn_override_pairwise and
	 * rsn_override_pairwise_2 to empty.
	 */
	if (!mrsno) {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set rsn_override_pairwise \"\"",
			i5_bss->ifname);
		WBD_INFO("%s\n", cmd);
		system(cmd);
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set rsn_override_pairwise_2 \"\"",
			i5_bss->ifname);
		WBD_INFO("%s\n", cmd);
		system(cmd);
		return;
	}

	/* Set RSNE Override pairwise. For 6G, rsn_override_pairwise setting is not required */
	if (!((I5_IFR_FROM_BSS(i5_bss))->band & BAND_6G)) {
		if (wbd_slave_get_security_details(i5_bss->ifname, &akm, mrsno,
			WBD_RSN_MODE_RSNO) == 0) {
			snprintf(cmd, sizeof(cmd),
				"hostapd_cli -i %s set rsn_override_pairwise \"%s\"",
				i5_bss->ifname, HAPD_CIPHER_SUITE_CCMP);
			WBD_INFO("%s\n", cmd);
			system(cmd);
		}
	}

	/* Set RSNE Override 2 pairwise */
	if (wbd_slave_get_security_details(i5_bss->ifname, &akm, mrsno, WBD_RSN_MODE_RSNOP) == 0) {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set rsn_override_pairwise_2 \"%s\"",
			i5_bss->ifname, HAPD_CIPHER_SUITE_GCMP_256);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}
}

/* Function to reload hostapd to apply the configuration changes */
static int
wbd_slave_hostapd_reload(i5_dm_device_type *device, i5_dm_interface_type *ifr)
{
	char cmd[WBD_MAX_BUF_512] = {0};
	i5_dm_bss_type *bss;
	int reloaded = 0;

	foreach_i5glist_item(bss, i5_dm_bss_type, ifr->bss_list) {
		if (!I5_BSS_IS_RELOAD_HAPD(bss)) {
			continue;
		}
		I5_BSS_UNSET_RELOAD_HAPD(bss);
		if (!reloaded) {
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s reload", bss->ifname);
			WBD_INFO("%s\n", cmd);
			if (system(cmd) == 0) {
				reloaded = 1;
			}
		}
	}
	if (!reloaded) {
		foreach_i5glist_item(bss, i5_dm_bss_type, ifr->bss_list) {
			if (!I5_BSS_IS_RELOAD_HAPD_WPA_PSK(bss)) {
				continue;
			}
			I5_BSS_UNSET_RELOAD_HAPD_WPA_PSK(bss);
			if (!reloaded) {
				snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s reload_wpa_psk",
					bss->ifname);
				WBD_INFO("%s\n", cmd);
				if (system(cmd) == 0) {
					reloaded = 1;
				}
			}
		}
	}
	return reloaded;
}

/* Function to handle WPS Backhaul creds change without restart on all Fronthauls */
void
wbd_slave_update_wps_bh_bss_config(uint8 wps_creds_flag)
{
	i5_dm_device_type *i5_self_device = i5DmGetSelfDevice();
	i5_dm_interface_type *i5_ifr;
	i5_dm_bss_type *i5_bss;

	/* handle WPS Backhaul creds change for only Self Fronthaul BSSs */
	foreach_i5glist_item(i5_ifr, i5_dm_interface_type, i5_self_device->interface_list) {
		foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr->bss_list) {
			if (!I5_IS_BSS_FRONTHAUL(i5_bss->mapFlags)) {
				continue;
			}
			if (WBD_WPS_BH_CREDS_IS_SSID_CHANGED(wps_creds_flag)) {
				wbd_slave_update_wps_bh_ssid(i5_bss, NULL);
				I5_BSS_SET_RELOAD_HAPD_WPA_PSK(i5_bss);
			}
			if (WBD_WPS_BH_CREDS_IS_PSK_CHANGED(wps_creds_flag)) {
				wbd_slave_update_wps_bh_wpa_psk(i5_bss, NULL);
				I5_BSS_SET_RELOAD_HAPD_WPA_PSK(i5_bss);
			}
		}
	}
}

/* Returns true if bss is configured to owe transition security otherwise false. */
static bool
wbd_slave_is_bss_configured_to_owe_transition(char *prefix, ieee1905_client_bssinfo_type *bss,
	i5_dm_bss_type *i5_bss)
{
	char *nvval;

	nvval = blanket_nvram_prefix_safe_get(prefix, NVRAM_OWE_TRANSITION_IFNAME);
	if (!I5_SSIDS_MATCH(bss->ssid, i5_bss->ssid) || (nvval[0] == '\0')) {
		WBD_DEBUG("BSS[%s] is not configured to owe transition mode as either SSID is not "
			"matching %s != %s or owe transition ifname(%s) is empty\n",
			i5_bss->ifname, (char *)bss->ssid.SSID, (char *)i5_bss->ssid.SSID, nvval);
		return FALSE;
	}

	nvval = blanket_nvram_prefix_safe_get(prefix, NVRAM_AKM);
	if ((!strncmp(nvval, "owe", sizeof("owe")) || (nvval[0] == '\0')) &&
		(bss->AuthType == IEEE1905_AUTH_OPEN)) {
		WBD_INFO("BSS[%s] is configued to owe transition mode\n", i5_bss->ifname);
		return TRUE;
	}

	WBD_DEBUG("BSS[%s] is not configued to owe transition mode nvval_akm[%s] AuthType[%d]\n",
		i5_bss->ifname, nvval, bss->AuthType);

	return FALSE;
}

/* Update security related settings akm, crypto etc to nvram and hostapd. */
static int
wbd_slave_update_security_settings(char *ifname, char *prefix,
	ieee1905_client_bssinfo_type *bss, i5_dm_bss_type *i5_bss)
{
	char akm[WBD_MAX_BUF_64] = {0}, crypto[WBD_MAX_BUF_16] = {0};
	char tmp[NVRAM_MAX_VALUE_LEN];
	char *nvval;
	char cmd[WBD_MAX_BUF_512] = {0};
	int mrsno;
	bool mrsno_changed = FALSE;

	/* Check is there any change in MRSNO */
	mrsno = IS_MAP_BSSINFO_MRSNO_ENAB(bss->flags) ? 1 : 0;
	if (blanket_nvram_prefix_match_set_int(prefix, NVRAM_MRSNO, mrsno, 0) != 0) {
		/* NVRAM commit is required because, this NVRAM is used while updating
		 * crypto and akm.
		 */
		WBD_INFO("MRSNO changed to %d, committing nvram\n", mrsno);
		nvram_commit();
		mrsno_changed = TRUE;
	}

	// Update akm in case there is a change.
	wbd_slave_1905AuthTypeToAKM(prefix, bss, akm, sizeof(akm));
	nvval = blanket_nvram_prefix_safe_get(prefix, NVRAM_AKM);
	if (mrsno_changed || compare_lists(nvval, akm)) {
		WBD_INFO("%s not matching %s != %s\n", NVRAM_AKM, nvval, akm);
		blanket_nvram_prefix_set(prefix, NVRAM_AKM, akm);
		if (!wbd_slave_update_akm(i5_bss)) {
			WBD_INFO("Failed to update akm for %s\n", ifname);
			return 0;
		}
		I5_BSS_SET_RELOAD_HAPD(i5_bss);
	}

	// Update crypto in case there is a change.
	ieee1905_1905EncrToCrypto(bss->EncryptType, crypto, sizeof(crypto));
	if (mrsno_changed ||
		!nvram_match(strcat_r_s(prefix, NVRAM_CRYPTO, tmp, sizeof(tmp)), crypto)) {
		WBD_INFO("%s not matching %s != %s\n", NVRAM_CRYPTO,
			blanket_nvram_prefix_safe_get(prefix, NVRAM_CRYPTO), crypto);
		blanket_nvram_prefix_set(prefix, NVRAM_CRYPTO, crypto);
		wbd_slave_update_crypto(i5_bss);
		I5_BSS_SET_RELOAD_HAPD(i5_bss);
	}

	// Update owe transition ifname in case there is a change.
	nvval = blanket_nvram_prefix_safe_get(prefix, NVRAM_OWE_TRANSITION_IFNAME);
	if (strncmp(nvval, bss->owe_transition_bss_name,
		sizeof(bss->owe_transition_bss_name)) != 0) {
		WBD_INFO("%s not matching %s != %s \n", NVRAM_OWE_TRANSITION_IFNAME,
			nvval, bss->owe_transition_bss_name);
		blanket_nvram_prefix_set(prefix, NVRAM_OWE_TRANSITION_IFNAME,
			bss->owe_transition_bss_name);
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set owe_transition_ifname \"%s\"",
			i5_bss->ifname, bss->owe_transition_bss_name);
		WBD_INFO("%s\n", cmd);
		system(cmd);
		I5_BSS_SET_RELOAD_HAPD(i5_bss);
	}

	return 1;
}

/* Check FBT NVRAM Settings is Matching or NOT */
static int
wbd_slave_is_bss_fbt_setting_match(char *ifname, char *prefix, ieee1905_client_bssinfo_type *bss)
{
	int matching = 0;
	int fbt_overds;
	wbd_info_t *info = wbd_get_ginfo();
	WBD_ENTER();

	/* DONT Check, If Agent want to Disable FBT */
	if (info->wbd_slave->wbd_fbt_agt == WBD_FBT_DEF_FBT_DISABLED) {
		if (wbd_is_fbt_nvram_enabled(prefix) == WBD_FBT_DEF_FBT_ENABLED) {
			WBD_INFO("FBT Disabled on Agent prefix[%s]\n", prefix);
		} else {
			matching = 1;
		}
		goto end;
	}

	/* DONT Check, If NO FBT Data in M2 */
	if (!IS_MAP_BSSINFO_BRCM_VS_FBT_TLV_RCVD(bss->flags)) {
		matching = 1;
		goto end;
	}

	if (bss->fbt_info.mdid != blanket_get_config_val_int(prefix,
			NVRAM_FBT_MDID, 0)) {
		WBD_INFO("%s not matching %s != %d\n", NVRAM_FBT_MDID,
			blanket_nvram_prefix_safe_get(prefix, NVRAM_FBT_MDID),
			bss->fbt_info.mdid);
		goto end;
	}

	fbt_overds = ((bss->fbt_info.ft_cap_policy & FBT_MDID_CAP_OVERDS) ? 1 : 0);
	if (fbt_overds != blanket_get_config_val_int(prefix,
		NVRAM_FBT_OVERDS, WBD_FBT_DEF_OVERDS)) {
		WBD_INFO("%s not matching %s != %d\n", NVRAM_FBT_OVERDS,
			blanket_nvram_prefix_safe_get(prefix, NVRAM_FBT_OVERDS),
			fbt_overds);
		goto end;
	}

	if (bss->fbt_info.tie_reassoc_interval != blanket_get_config_val_int(prefix,
		NVRAM_FBT_REASSOC_TIME, 0)) {
		WBD_INFO("%s not matching %s != %d\n", NVRAM_FBT_REASSOC_TIME,
			blanket_nvram_prefix_safe_get(prefix, NVRAM_FBT_REASSOC_TIME),
			bss->fbt_info.tie_reassoc_interval);
		goto end;
	}
	matching = 1;
end:
	WBD_INFO("prefix[%s] ssid[%s] FBT Settings are %s\n",
		prefix, bss->ssid.SSID, (matching ? "Matching" : "No Match"));
	WBD_EXIT();
	return matching;
}

/* Apply BSS configuration to its BSS, if changed */
static int
wbd_slave_update_bss_config(char *ifname, char *prefix,
	ieee1905_client_bssinfo_type *bss, i5_dm_bss_type *i5_bss)
{
	char tmp[NVRAM_MAX_VALUE_LEN];
	uint8 wps_creds_flag = 0;
	int nv_mld_unit;
	char akm[WBD_MAX_BUF_64] = {0}, *nvval_akm;

	wbd_slave_1905AuthTypeToAKM(prefix, bss, akm, sizeof(akm));
	if (WBD_IS_CFG_WITH_RESTART(wbd_get_ginfo()->wbd_slave->flags)) {
		bool is_owe_transition;
		char cmd[WBD_MAX_BUF_512] = {0};
		/*
		 * Owe transition is possible only if the current akm value in nvram and received
		 * akm from controller is set to either open or owe. Since enabling owe transition
		 * involves two steps so for restart enabled case update the nvram and hostapd
		 * config for security related changes to avoid multiple restarts.
		 */
		nvval_akm = blanket_nvram_prefix_safe_get(prefix, NVRAM_AKM);
		is_owe_transition = (!strncmp(akm, "owe", sizeof("owe")) || (akm[0] == '\0')) &&
			(!strncmp(nvval_akm, "owe", sizeof("owe")) || (nvval_akm[0] == '\0'));
		if (is_owe_transition &&
			!wbd_slave_is_bss_configured_to_owe_transition(prefix, bss, i5_bss)) {
			WBD_INFO("%s: owe transition nvval_akm/akm[%s/%s] updating security\n",
				ifname, nvval_akm, akm);
			wbd_slave_update_security_settings(ifname, prefix, bss, i5_bss);
			if (I5_BSS_IS_RELOAD_HAPD(i5_bss)) {
				snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s reload",
					i5_bss->ifname);
				WBD_INFO("%s\n", cmd);
				system(cmd);
			}
		}
		WBD_INFO("Configuration with restart is enabled. So skip update config\n");
		return 1;
	}

	if (IS_MAP_BSSINFO_BRCM_VS_TLV_RCVD(bss->flags)) {
		(void)wbd_slave_update_ssid_advertisement(ifname, prefix, bss->Closed);
	} else {
		/* Make dedicated backhaul hidden if the controller is from different vendor */
		(void)wbd_slave_make_bh_bss_hidden(ifname, prefix, bss);
	}

	if (!nvram_match(strcat_r_s(prefix, NVRAM_SSID, tmp, sizeof(tmp)),
		(char *)bss->ssid.SSID)) {
		int closed = 0;
		WBD_INFO("%s not matching %s != %s\n", NVRAM_SSID,
			blanket_nvram_prefix_safe_get(prefix, NVRAM_SSID), bss->ssid.SSID);
		blanket_nvram_prefix_set(prefix, NVRAM_SSID, (const char*)bss->ssid.SSID);
		wbd_slave_update_ssid(i5_bss, &bss->ssid);
		/* Hidden SSID do not get updated on FW, with hostapd reload  */
		blanket_get_closed(ifname, &closed);
		if (closed) {
			wlc_ssid_t arg_ssid;
			(void)memcpy_s(arg_ssid.SSID, sizeof(arg_ssid.SSID),
				bss->ssid.SSID, bss->ssid.SSID_len);
			arg_ssid.SSID_len = bss->ssid.SSID_len;
			blanket_set_ssid(i5_bss->ifname, &arg_ssid);
		}
		I5_BSS_SET_RELOAD_HAPD(i5_bss);
	}

	if (I5_IS_BSS_BACKHAUL(i5_bss->mapFlags) &&
		!nvram_match(NVRAM_MAP_BH_SSID, (char*)bss->ssid.SSID)) {
		WBD_INFO("%s not matching %s != %s\n", NVRAM_MAP_BH_SSID,
			blanket_nvram_prefix_safe_get(NULL, NVRAM_MAP_BH_SSID),
			bss->ssid.SSID);
		blanket_nvram_prefix_set(NULL, NVRAM_MAP_BH_SSID,
			(const char*)bss->ssid.SSID);
		wps_creds_flag |= WBD_FLAGS_WPS_BH_CREDS_SSID;
	}

	if (!wbd_slave_is_bss_configured_to_owe_transition(prefix, bss, i5_bss)) {
		if (!wbd_slave_update_security_settings(ifname, prefix, bss, i5_bss)) {
			return 0;
		}
	}

	if ((!nvram_match(strcat_r_s(prefix, NVRAM_WPA_PSK, tmp, sizeof(tmp)),
		(const char*)bss->NetworkKey.key))) {
		WBD_INFO("%s not matching %s != %s\n", NVRAM_WPA_PSK,
			blanket_nvram_prefix_safe_get(prefix, NVRAM_WPA_PSK),
			bss->NetworkKey.key);
		blanket_nvram_prefix_set(prefix, NVRAM_WPA_PSK,
				(const char*)bss->NetworkKey.key);
		wbd_slave_update_wpa_psk(i5_bss, &bss->NetworkKey);
		I5_BSS_SET_RELOAD_HAPD_WPA_PSK(i5_bss);
	}

	if (I5_IS_BSS_BACKHAUL(i5_bss->mapFlags) &&
		(!nvram_match(NVRAM_MAP_BH_PASSPHRASE, (const char*)bss->NetworkKey.key))) {
		WBD_INFO("%s not matching %s != %s\n", NVRAM_MAP_BH_PASSPHRASE,
			blanket_nvram_prefix_safe_get(NULL, NVRAM_MAP_BH_PASSPHRASE),
			bss->NetworkKey.key);
		blanket_nvram_prefix_set(NULL, NVRAM_MAP_BH_PASSPHRASE,
				(const char*)bss->NetworkKey.key);
		wps_creds_flag |= WBD_FLAGS_WPS_BH_CREDS_PSK;
	}

	if (wps_creds_flag > 0) {
		wbd_slave_update_wps_bh_bss_config(wps_creds_flag);
	}

	wbd_slave_update_hapd_wps_config(i5_bss, NULL);

	/* If AKM has DPP, then set connector, csign and netaccess key */
	if (find_in_list(akm, "dpp")) {
		bool dpp_updated = FALSE;

		if (!nvram_match(strcat_r_s(prefix, NVRAM_DPP_CONNECTOR, tmp, sizeof(tmp)),
			(char*)bss->dpp_connector)) {
			WBD_INFO("%s not matching %s != %s\n", NVRAM_DPP_CONNECTOR,
				blanket_nvram_prefix_safe_get(prefix, NVRAM_DPP_CONNECTOR),
				bss->dpp_connector);
			blanket_nvram_prefix_set(prefix, NVRAM_DPP_CONNECTOR,
				(const char*)bss->dpp_connector);
			dpp_updated = TRUE;
		}

		if (!nvram_match(strcat_r_s(prefix, NVRAM_DPP_CSIGN, tmp, sizeof(tmp)),
			(char*)bss->dpp_csign)) {
			WBD_INFO("%s not matching %s != %s\n", NVRAM_DPP_CSIGN,
				blanket_nvram_prefix_safe_get(prefix, NVRAM_DPP_CSIGN),
				bss->dpp_csign);
			blanket_nvram_prefix_set(prefix, NVRAM_DPP_CSIGN,
				(const char*)bss->dpp_csign);
			dpp_updated = TRUE;
		}

		if (dpp_updated) {
			blanket_nvram_prefix_set(prefix, NVRAM_DPP_NETACCESS_KEY,
				blanket_nvram_prefix_safe_get(WBD_HS_MAP_AGENT_PREFIX,
				NVRAM_DPP_NETACCESS_KEY));

			wbd_slave_update_hapd_dpp_config(i5_bss, NULL, prefix);
		}
	}

	wbd_slave_set_map_bss_type(i5_bss->ifname, i5_bss->mapFlags, NULL);
	wbd_slave_update_dpp_controller_config(i5_bss, NULL);

	/* Check FBT NVRAM Settings is Matching or NOT */
	if (!wbd_slave_is_bss_fbt_setting_match(ifname, prefix, bss)) {
		/* Set default nvrams and Enable/Disable FBT on this BSS */
		wbd_slave_apply_default_ap_nvrams_fbt(ifname, prefix, bss, i5_bss, TRUE);
		wbd_slave_update_hapd_fbt_config(i5_bss->ifname, NULL);
	}

	if (WBD_IS_MLD_NLINKS_RECONFIG(wbd_get_ginfo()->wbd_slave->flags)) {
		nv_mld_unit = blanket_get_config_val_int(prefix, NVRAM_MLD_UNIT,
			I5_INVALID_MLD_UNIT);
		if (nv_mld_unit != 0) {
			WBD_INFO("BSS: %s%s=%d  modifying in HAPD", prefix, NVRAM_MLD_UNIT,
				nv_mld_unit);
			wbd_slave_update_hapd_mldunit(i5_bss);
		}
	}

	return 1;
}

/* Check the settings common to STA and AP. Return TRUE if the settings are already there */
static int
wbd_slave_same_bss_common_setting(char *ifname, char *prefix, ieee1905_client_bssinfo_type *bss,
	i5_dm_interface_type *i5_ifr)
{
	int ret = 0, mrsno = 0;
	char tmp[NVRAM_MAX_VALUE_LEN];
	char akm[WBD_MAX_BUF_64] = {0}, crypto[WBD_MAX_BUF_16] = {0};
	i5_dm_bss_type *i5_bss = NULL;
	bool is_bsta;

	is_bsta = ((bss->map_flag & IEEE1905_MAP_FLAG_STA) ? TRUE : FALSE);

	/* For bSTA or if the BSS is disabled, then I5 BSS list will not have the BSS */
	if (!is_bsta && !bss->disabled) {
		i5_bss = wbd_ds_get_i5_bss_match_ifname_in_ifr(i5_ifr, ifname, NULL);
		if (i5_bss == NULL) {
			WBD_ERROR("Unexpected!! No bss found for %s\n", ifname);
			goto no_match;
		}
		if (!wbd_slave_update_bss_config(ifname, prefix, bss, i5_bss)) {
			WBD_INFO("Updating config of bss[%s] failed. Need restart\n", ifname);
			goto no_match;
		}
	}

	if (!nvram_match(strcat_r_s(prefix, NVRAM_SSID, tmp, sizeof(tmp)),
		(char*)bss->ssid.SSID)) {
		WBD_INFO("%s not matching %s != %s\n", NVRAM_SSID,
			blanket_nvram_prefix_safe_get(prefix, NVRAM_SSID), bss->ssid.SSID);
		goto no_match;
	}
	if (!nvram_match(strcat_r_s(prefix, NVRAM_WPA_PSK, tmp, sizeof(tmp)),
		(const char*)bss->NetworkKey.key)) {
		WBD_INFO("%s not matching %s != %s\n", NVRAM_WPA_PSK,
			blanket_nvram_prefix_safe_get(prefix, NVRAM_WPA_PSK), bss->NetworkKey.key);
		goto no_match;
	}

	if (i5_bss && !wbd_slave_is_bss_configured_to_owe_transition(prefix, bss, i5_bss)) {
		wbd_slave_1905AuthTypeToAKM(prefix, bss, akm, sizeof(akm));
		if (compare_lists(blanket_nvram_prefix_safe_get(prefix, NVRAM_AKM), akm)) {
			WBD_INFO("%s not matching %s != %s\n", NVRAM_AKM,
				blanket_nvram_prefix_safe_get(prefix, NVRAM_AKM), akm);
			goto no_match;
		}

		ieee1905_1905EncrToCrypto(bss->EncryptType, crypto, sizeof(crypto));
		if (!nvram_match(strcat_r_s(prefix, NVRAM_CRYPTO, tmp, sizeof(tmp)), crypto)) {
			WBD_INFO("%s not matching %s != %s\n", NVRAM_CRYPTO,
				blanket_nvram_prefix_safe_get(prefix, NVRAM_CRYPTO), crypto);
			goto no_match;
		}
	}

	mrsno = IS_MAP_BSSINFO_MRSNO_ENAB(bss->flags) ? 1 : 0;
	if (mrsno != (blanket_get_config_val_int(prefix, NVRAM_MRSNO, 0))) {
		WBD_INFO("%s%s not matching %s != %d\n", prefix, NVRAM_MRSNO,
			blanket_nvram_prefix_safe_get(prefix, NVRAM_MRSNO), mrsno);
		goto no_match;
	}

	ret = 1;

no_match:
	WBD_INFO("prefix[%s] %s ssid[%s] key[%s] AuthType[%x] akm[%s] EncryptType[%x] crypto[%s] "
		"mrsno[%d] ret[%d]. %s\n",
		prefix, (is_bsta ? "bSTA" : "AP"), bss->ssid.SSID, bss->NetworkKey.key,
		bss->AuthType, akm, bss->EncryptType, crypto, mrsno, ret,
		(ret ? "Matching" : "No Match"));

	return ret;
}

/* Return TRUE if the settings are already there */
static int
wbd_slave_same_bss_setting(char *ifname, char *prefix, ieee1905_client_bssinfo_type *bss,
	int is_primary, i5_dm_interface_type *i5_ifr, int8 *mld_unit, int subunit,
	ieee1905_policy_config *policy)
{
	int ret = 0;
	char tmp[NVRAM_MAX_VALUE_LEN], strmap[WBD_MAX_BUF_16] = {0};
	char strclosed[WBD_MAX_BUF_16] = {0};
	char strisolate[WBD_MAX_BUF_16] = {0};
	int bss_enabled = 0;
	bool is_mlo_enabled = FALSE;
	i5_agent_ap_mld_conf_t *agent_ap_mld = NULL;
	wbd_info_t *info = wbd_get_ginfo();

	/* If the BSS is disabled and in forced inactive list, then no need to check */
	if (bss->disabled && i5DmFindForcedInactiveMain(ifname)) {
		WBD_INFO("BSS[%s] is disabled and in forced inactive list. No need to check\n",
			ifname);
		return 1;
	}

	if (!wbd_slave_same_bss_common_setting(ifname, prefix, bss, i5_ifr)) {
		goto no_match;
	}

	if (bss->AuthType & IEEE1905_AUTH_DPP) {
		/* No need to check for netaccess key bcoz, if the connector is different then
		 * netaccess key also will be different
		 */
		if (!nvram_match(strcat_r_s(prefix, NVRAM_DPP_CONNECTOR, tmp, sizeof(tmp)),
			(char*)bss->dpp_connector)) {
			WBD_INFO("%s not matching %s != %s\n", NVRAM_DPP_CONNECTOR,
				blanket_nvram_prefix_safe_get(prefix, NVRAM_DPP_CONNECTOR),
				bss->dpp_connector);
			goto no_match;
		}

		if (!nvram_match(strcat_r_s(prefix, NVRAM_DPP_CSIGN, tmp, sizeof(tmp)),
			(char*)bss->dpp_csign)) {
			WBD_INFO("%s not matching %s != %s\n", NVRAM_DPP_CSIGN,
				blanket_nvram_prefix_safe_get(prefix, NVRAM_DPP_CSIGN),
				bss->dpp_csign);
			goto no_match;
		}
	}

	/* Profile 2 testbeds are not including some map flags in M2. For example, "profile 2
	 * disallowed" is set only in Multi-AP policy config request, but not in M2. So avoid
	 * restart in certification for map flags change. This is required till it is properly
	 * fixed in Profile 2 testbeds
	 */
	if (!I5_IS_MAP_CERT(((i5_config_type *)ieee1905_get_i5_config())->flags)) {
		snprintf(strmap, sizeof(strmap), "%d", bss->map_flag);
		if (!nvram_match(strcat_r_s(prefix, NVRAM_MAP, tmp, sizeof(tmp)), strmap)) {
			WBD_INFO("%s not matching %s != %s\n", NVRAM_MAP,
				blanket_nvram_prefix_safe_get(prefix, NVRAM_MAP), strmap);
			goto no_match;
		}
	}

	bss_enabled = bss->disabled ? 0 : 1;
	if (bss_enabled != (blanket_get_config_val_int(prefix, NVRAM_BSS_ENABLED, 0))) {
		WBD_INFO("%s not matching %s != %d\n", NVRAM_BSS_ENABLED,
			blanket_nvram_prefix_safe_get(prefix, NVRAM_BSS_ENABLED), bss_enabled);
		goto no_match;
	}

	/* Check RADIO NVRAM only on primary */
	if (is_primary && !(blanket_get_config_val_int(prefix, NVRAM_RADIO, 0))) {
		WBD_INFO("%s not matching %s != %d\n", NVRAM_RADIO,
			blanket_nvram_prefix_safe_get(prefix, NVRAM_RADIO), 1);
		goto no_match;
	}

	if (!bss->disabled && !ieee1905_find_in_all_lanifnames_list(ifname)) {
		WBD_INFO("%s not in all lanifnames\n", ifname);
		goto no_match;
	}

	snprintf(strclosed, sizeof(strclosed), "%d", bss->Closed);
	if (IS_MAP_BSSINFO_BRCM_VS_TLV_RCVD(bss->flags) &&
		!nvram_match(strcat_r_s(prefix, NVRAM_CLOSED, tmp, sizeof(tmp)), strclosed)) {
		WBD_INFO("%s not matching %s != %s\n", NVRAM_CLOSED,
			blanket_nvram_prefix_safe_get(prefix, NVRAM_CLOSED), strclosed);
		goto no_match;
	}

	snprintf(strisolate, sizeof(strisolate), "%d", bss->isolate);
	if (IS_MAP_BSSINFO_BRCM_VS_TLV_RCVD(bss->flags) &&
		!nvram_match(strcat_r_s(prefix, NVRAM_ISOLATE, tmp, sizeof(tmp)), strisolate)) {
		WBD_INFO("%s not matching %s != %s\n", NVRAM_ISOLATE,
			blanket_nvram_prefix_safe_get(prefix, NVRAM_ISOLATE), strisolate);
		goto no_match;
	}

	/* Check FBT NVRAM Settings is Matching or NOT */
	if (!wbd_slave_is_bss_fbt_setting_match(ifname, prefix, bss)) {
		goto no_match;
	}

	/* mldx_ifnames setting. Check whether SSID and RUID pair is part of MLD or not
	 * Also check vendor-specific flags to override map_mlo_eht_mode NVRAM.
	 */
	is_mlo_enabled = wbd_slave_is_mlo_possible_for_ifr_and_ssid(&policy->agent_ap_mld_conf,
		&bss->ssid, i5_ifr->InterfaceId, &agent_ap_mld);
	if (!agent_ap_mld) {
		int expected_mlo_mode = 0, expected_eht_mode = 0;

		/* Check if vendor-specific MLO/EHT flags are valid */
		if (IS_MAP_BSSINFO_VS_MLO_EHT_VALID(bss->flags)) {
			/* Use vendor-specific flags */
			expected_mlo_mode = IS_MAP_BSSINFO_VS_BSS_MLO_ENABLED(bss->flags) ? 1 : 0;
			expected_eht_mode = IS_MAP_BSSINFO_VS_BSS_EHT_ENABLED(bss->flags) ? 1 : 0;
		} else {
			/* Use map_mlo_eht_mode NVRAM (backward compatible) */
			expected_mlo_mode =
				(WBD_IS_BKT_SLV_ENB_BSS_MLO_MODE(info->wbd_slave->flags) ? 1 : 0);
			expected_eht_mode =
				(WBD_IS_BKT_SLV_ENB_BSS_EHT_MODE(info->wbd_slave->flags) ? 1 : 0);
		}

		/* bss_mlo_mode should be 0 */
		if (!expected_mlo_mode &&
			(blanket_get_config_val_int(prefix, NVRAM_BSS_MLO_MODE, 1) != 0)) {
			WBD_INFO("%s not matching %s != %d\n", NVRAM_BSS_MLO_MODE,
				blanket_nvram_prefix_safe_get(prefix, NVRAM_BSS_MLO_MODE), 0);
			goto no_match;
		}

		/* bssehtmode should be 0 */
		if (!expected_eht_mode &&
			(blanket_get_config_val_int(prefix, NVRAM_EHT_BSSEHTMODE, 1) != 0)) {
			WBD_INFO("%s not matching %s != %d\n", NVRAM_EHT_BSSEHTMODE,
				blanket_nvram_prefix_safe_get(prefix, NVRAM_EHT_BSSEHTMODE), 0);
			goto no_match;
		}
	} else {
		/* bss_mlo_mode should be 1 */
		if (blanket_get_config_val_int(prefix, NVRAM_BSS_MLO_MODE, 1) != 1) {
			WBD_INFO("%s not matching %s != %d\n", NVRAM_BSS_MLO_MODE,
				blanket_nvram_prefix_safe_get(prefix, NVRAM_BSS_MLO_MODE), 1);
			goto no_match;
		}

		/* bssehtmode should be 1 */
		if (blanket_get_config_val_int(prefix, NVRAM_EHT_BSSEHTMODE, 1) != 1) {
			WBD_INFO("%s not matching %s != %d\n", NVRAM_EHT_BSSEHTMODE,
				blanket_nvram_prefix_safe_get(prefix, NVRAM_EHT_BSSEHTMODE), 1);
			goto no_match;
		}
	}

	/* If the MLO is disabled, mld_unit = -1 */
	if (!is_mlo_enabled) {
		*mld_unit = -1;

	/* If the MLO is enabled, and if the interface is main link, increase the mld_unit and
	 * add SSID MLD unit with the bssindex to the list.
	 */
	} else if (I5_IFR_IS_MAIN_LINK(i5_ifr)) {
		*mld_unit = subunit;
		wbd_slave_add_ssid_in_ssid_mldunit_map(&bss->ssid, (*mld_unit));
	}

	if ((*mld_unit) != -1) {
		/* If it is part of MLD, then the ifname should not be present in mldx_ifnames
		 * NVRAM. If it is not part of MLD, then the ifname should be present in
		 * mldx_ifnames NVRAM
		 */
		if (blanket_nvram_prefix_match_mld_ifnames((*mld_unit), ifname,
			is_mlo_enabled) == 1) {
			goto no_match;
		}
	} else {
		is_mlo_enabled = 0;
		if (wbd_slave_remove_ifname_from_mldxifnames(ifname) == 0) {
			WBD_DEBUG("%s : Disable MLO for SSID %s as the MLD unit is -1\n",
				ifname, bss->ssid.SSID);
			goto no_match;
		}
	}

	/* All the required settings are matching */
	ret = 1;

no_match:
	WBD_INFO("prefix[%s] map_flag[0x%x] isClosed[%d] isolate[%d] flags[%d]  %s mdid[%d] "
		"ft_cap_policy[%d] tie_reassoc_time[%d] is_mlo_enabled[%d] MLDUnit[%d] ret[%d]. "
		"%s\n",
		prefix, bss->map_flag, bss->Closed, bss->isolate, bss->flags,
		IS_MAP_BSSINFO_BRCM_VS_FBT_TLV_RCVD(bss->flags) ? "MDID in M2" : "MDID NOT in M2",
		bss->fbt_info.mdid, bss->fbt_info.ft_cap_policy,
		bss->fbt_info.tie_reassoc_interval, is_mlo_enabled, (*mld_unit), ret,
		ret ? "Matching" : "No Match");

	return ret;
}

int
wbd_slave_move_ifname_to_list(char *ifname, char *nvname_from, char *nvname_to)
{
	int ret = -1;

	if (wbd_slave_remove_ifname_from_list(ifname, nvname_from) == 0) {
		ret = 0;
	}

	if (wbd_slave_add_ifname_to_list(ifname, nvname_to) == 0) {
		ret = 0;
	}

	return ret;
}

/* Update the local BSS map flags from the BSS info recieved on M2 from controller */
static void
wbd_slave_update_mapflags_from_bss_info(i5_dm_interface_type *i5_ifr,
	ieee1905_client_bssinfo_type *bss)
{
	i5_dm_bss_type *i5_bss;

	/* Search the BSS from interface list based on the SSID */
	foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr->bss_list) {
		if (!WBD_SSIDS_MATCH(bss->ssid, i5_bss->ssid)) {
			continue;
		}
		i5_bss->mapFlags = bss->map_flag;
	}
}

/* For the new BSS, we need to get the AP MLD from NVRAM. It will be either
 * mldx_macaddr(x is the mld_unit) or from hardware address of the main interfaces index.
 * Main interface index will be same as mld unit
 */
static void
wbd_slave_get_ap_mld_for_new_bss(int mld_unit, struct ether_addr *ap_mld)
{
	char *nvval, main_ap_prefix[IFNAMSIZ * 2], nvname[NVRAM_MAX_PARAM_LEN];
	i5_dm_interface_type *i5_ifr = NULL;

	snprintf(nvname, sizeof(nvname), "mld%d_macaddr", mld_unit);
	nvval = blanket_nvram_safe_get(nvname);
	if ((nvval[0] == '\0') || (!wbd_ether_atoe(nvval, ap_mld))) {
		i5_ifr = i5DmFindMainMLOLinkInterface();
		if (i5_ifr == NULL) {
			goto end;
		}

		WBD_INFO("Main Link is %s\n", i5_ifr->ifname);
		if (mld_unit == 0) {
			snprintf(main_ap_prefix, sizeof(main_ap_prefix), "%s_", i5_ifr->ifname);
		} else {
			snprintf(main_ap_prefix, sizeof(main_ap_prefix), "%s.%d_", i5_ifr->ifname,
				mld_unit);
		}
		nvval = blanket_nvram_prefix_safe_get(main_ap_prefix, NVRAM_HWADDR);
		if ((nvval[0] == '\0') || (!wbd_ether_atoe(nvval, ap_mld))) {
			WBD_INFO("main_ap_prefix[%s] failed to convert hwaddr[%s] to mac addr\n",
				main_ap_prefix, nvval);
			goto end;
		}
	}

end:
	WBD_EXIT();
}

/* Add newly created BSS to the ieee1905 lib */
static i5_dm_bss_type *
wbd_slave_add_bss_to_ieee1905(char *radio_ifname, char *radio_prefix,
	char *bss_ifname,  char *bss_prefix, ieee1905_client_bssinfo_type *bss_info, int8 mld_unit,
	int is_pseudo)
{
	char *nvval;
	unsigned char radio_mac[IEEE1905_MAC_ADDR_LEN], bss_mac[IEEE1905_MAC_ADDR_LEN];
	chanspec_t chspec = 0x0;
	struct ether_addr ap_mld = ether_null;
	i5_dm_bss_type *i5_bss = NULL;
	wbd_slave_item_t *slave = NULL;
	wbd_info_t *info = (wbd_info_t*)wbd_get_ginfo();
	int ret = WBDE_OK, bssehtmode;

	WBD_ENTER();

	nvval = blanket_nvram_prefix_safe_get(radio_prefix, NVRAM_HWADDR);
	if ((nvval[0] == '\0') || (i5String2MacAddr(nvval, radio_mac) == NULL)) {
		WBD_DEBUG("Interface[%s] prefix[%s] failed to convert hwaddr[%s] to mac addr\n",
			radio_ifname, radio_prefix, nvval);
		goto end;
	}

	nvval = blanket_nvram_prefix_safe_get(bss_prefix, NVRAM_HWADDR);
	if ((nvval[0] == '\0') || (i5String2MacAddr(nvval, bss_mac) == NULL)) {
		WBD_DEBUG("Bss[%s] prefix[%s] failed to convert hwaddr[%s] to mac addr\n",
			bss_ifname, bss_prefix, nvval);
		goto end;
	}

	(void)blanket_probe(radio_ifname);
	blanket_get_chanspec(radio_ifname, &chspec);

	if (mld_unit != -1) {
		/* For the new BSS, we need to get the AP MLD from NVRAM. It will be either
		 * mldx_macaddr(x is the mld_unit) or from hardware address of the main interfaces
		 * index. Main interface index will be same as mld unit
		 */
		wbd_slave_get_ap_mld_for_new_bss(mld_unit, &ap_mld);
	} else if (is_pseudo) {
		/* In case of pseudo MLO, BSSID will be the MLD address */
		eacopy(bss_mac, &ap_mld);
	}

	/* Check and if not present add wbd slave pointer for the bss. Which is required for sta
	 * steering, adding sta's to monitor list etc. After processing configuration for all the
	 * radios (once all the bss are created in each radio) the wbd_slave pointers for all the
	 * bss will be initialized.
	 */
	slave = wbd_ds_find_slave_ifname_in_blanket_slave(info->wbd_slave, bss_ifname, &ret);
	if (!slave) {
		ret = wbd_ds_create_slave_for_band(info->wbd_slave, WBD_BAND_LAN_2G, &slave);
		if (ret == WBDE_OK) {
			wbd_slave_type_t slave_type;

			wbd_slave_identify_slave_type(info, &slave_type);
			strlcpy(slave->wbd_ifr.ifr.ifr_name, bss_ifname, IFNAMSIZ);
			slave->wlif_hdl = wl_wlif_init(info->hdl, slave->wbd_ifr.ifr.ifr_name,
				NULL, NULL, "wbd");
			slave->slave_type = slave_type;
			WBD_INFO("Interface[%s] bss[%s] slave added \n", radio_ifname, bss_ifname);
		}
	}

	i5_bss = ieee1905_add_bss(radio_mac, bss_mac, bss_info->ssid.SSID, bss_info->ssid.SSID_len,
		(unsigned short)chspec, bss_ifname, bss_info->map_flag,
		(unsigned char *)&ap_mld, mld_unit);
	if (!i5_bss) {
		WBD_INFO("Interface[%s] failed to add bss[%s] to ieee1905\n",
			radio_ifname, bss_ifname);
		goto end;
	}
	i5_bss->bssidx = bss_info->bssidx;
	WBDSTRNCPY(i5_bss->prefix, bss_prefix, sizeof(i5_bss->prefix));

	/* Get eht_bssehtmode from NVRAM and set/unset the BSS flag. Driver is not up at this
	 * point.
	 */
	bssehtmode = blanket_get_config_val_int(bss_prefix, NVRAM_EHT_BSSEHTMODE, 1);
	if (bssehtmode == 0) {
		I5_BSS_SET_EHT_MODE_DISABLED(i5_bss);
		WBD_INFO("BSS[%s] EHT mode disabled from NVRAM (eht_bssehtmode=%d)\n",
			bss_ifname, bssehtmode);
	} else {
		I5_BSS_UNSET_EHT_MODE_DISABLED(i5_bss);
		WBD_INFO("BSS[%s] EHT mode enabled from NVRAM (eht_bssehtmode=%d)\n",
			bss_ifname, bssehtmode);
	}

	WBD_INFO("Interface[%s] bss[%s] bssid["I5_MAC_DELIM_FMT"] mld["MACF"] mld_unit[%d] "
		"added to ieee1905\n",
		radio_ifname, bss_ifname, I5_MAC_PRM(bss_mac), ETHER_TO_MACF(ap_mld), mld_unit);

end:
	WBD_EXIT();
	return i5_bss;
}

/* Append the line "<param>=<in_val>/<def_val>" to the given file */
static void
wbd_slave_fill_param_to_config_file(FILE *fp, char *param, char *in_val, char *def_val)
{
	char buf[WBD_MAX_BUF_4096] = {0};
	char *val = in_val;

	if (!param) {
		return;
	}

	if (!in_val || in_val[0] == '\0') {
		if (!def_val || def_val[0] == '\0') {
			return;
		} else {
			val = def_val;
		}
	}

	snprintf(buf, sizeof(buf), "%s=%s\n", param, val);

	/* Explicitly terminate the buffer with '\n\0' */
	buf[sizeof(buf) - 2] = '\n';
	buf[sizeof(buf) - 1] = '\0';

	fprintf(fp, "%s",  buf);
}

/* Helper function to covert akm to wpa in hostapd.conf file */
static int
wbd_slave_conv_akm_to_wpa(char *vif_prefix, int akm)
{
	int wpa = HAPD_SEC_OPEN;

	if (akm & HAPD_AKM_PSK) {
		wpa |= HAPD_SEC_WPA;
	}

	if (akm & HAPD_AKM_PSK2) {
		wpa |= HAPD_SEC_WPA2;
	}

	if (akm & (HAPD_AKM_WPA3_DPP | HAPD_AKM_WPA3_SAE | HAPD_AKM_WPA3_SAE_EXT | HAPD_AKM_OWE)) {
		wpa |= HAPD_SEC_WPA2;
		wpa &= ~HAPD_SEC_WPA;
	}

	WBD_INFO("Prefix[%s] converted akm[0x%x] to wpa[0x%x]\n", vif_prefix, akm, wpa);
	return wpa;
}

/* Set multi_ap bss type as BH, FH or BH/FH */
static void
wbd_slave_set_map_bss_type(char *ifname, unsigned char mapFlags, FILE *fp)
{
	char * str_val = NULL;
	char cmd[WBD_MAX_BUF_512] = {0};

	if (I5_IS_BSS_FRONTHAUL(mapFlags) && I5_IS_BSS_BACKHAUL(mapFlags)) {
		str_val = "3";
	} else if (I5_IS_BSS_BACKHAUL(mapFlags)) {
		str_val = "1";
	} else if (I5_IS_BSS_FRONTHAUL(mapFlags)) {
		str_val = "2";
	}
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "multi_ap", str_val, "");
	} else if (str_val) {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set multi_ap \"%s\"",
			ifname, str_val);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}
}

/* Set dpp_controller config on first fronthaul */
static void
wbd_slave_update_dpp_controller_config(i5_dm_bss_type *i5_bss, FILE *fp)
{
	char *ipaddr = NULL;
	char *pkhash;
	char vif_prefix[IFNAMSIZ+18] = {0};
	char tmp[WBD_MAX_BUF_256] = {0};
	char cmd[WBD_MAX_BUF_512] = {0};
	i5_dm_interface_type *i5_ifr = (i5_dm_interface_type *)WBD_I5LL_PARENT(i5_bss);

	/* Set DPP relay only if it is not set in fronthaul BSS */
	if (!I5_IS_BSS_FRONTHAUL(i5_bss->mapFlags) ||
		I5_IFR_SELF_IS_DPP_RELAY_SET(i5_ifr->self_data)) {
		goto end;
	}

	pkhash = blanket_nvram_prefix_safe_get(NULL, "map_ctrl_pkhash");
	if (pkhash[0] == '\0') {
		WBD_INFO("Controller pkhash not set\n");
		goto end;
	}

	snprintf(vif_prefix, sizeof(vif_prefix), "%s_", i5_bss->ifname);
	blanket_get_config_val_str(vif_prefix, "ctrl_ipaddr", "127.0.0.1", &ipaddr);
	snprintf(tmp, sizeof(tmp), "ipaddr=%s pkhash=%s ", ipaddr, pkhash);
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "dpp_controller", tmp, "");
		i5_ifr->self_data->self_flags |= I5_IFR_SELF_FLAG_DPP_RELAY_SET;
	} else {
		char result[WBD_MAX_BUF_512] = {0};

		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s dpp_relay_add_controller "
			"\"%s %s\"", i5_bss->ifname, ipaddr, pkhash);
		WBD_INFO("%s\n", cmd);
		if (wbd_blanket_util_run_hapd_wpasupp_cmd(cmd, result, sizeof(result)) == WBDE_OK) {
			if (strstr(result, "OK")) {
				i5_ifr->self_data->self_flags |= I5_IFR_SELF_FLAG_DPP_RELAY_SET;
			} else {
				WBD_ERROR("Failed to execute hostapd command %s. Error %s\n",
					cmd, result);
			}
		}
	}
end:
	/* Copy mapFlags to interface here */
	i5_ifr->mapFlags |= i5_bss->mapFlags;
}

/* Write WPS configuration to hapd.conf file. If file pointer provided is NULL set it using CLI */
static void
wbd_slave_update_hapd_wps_config(i5_dm_bss_type *i5_bss, FILE *fp)
{
	int skip_pin;
	i5_dm_bss_type *bss = NULL;
	i5_dm_interface_type *i5_ifr = (i5_dm_interface_type *)WBD_I5LL_PARENT(i5_bss);
	i5_dm_device_type *i5_dev = (i5_dm_device_type *)WBD_I5LL_PARENT(i5_ifr);
	char tmp[WBD_MAX_BUF_256] = {0};
	char cmd[WBD_MAX_BUF_512] = {0};
	char *strptr;
	char prefix[IFNAMSIZ+18] = {0};

	if (!I5_IS_BSS_FRONTHAUL(i5_bss->mapFlags)) {
		WBD_DEBUG("%s:WPS is possible only on Fronthaul mapFlag[0x%x]\n",
			i5_bss->ifname, i5_bss->mapFlags);
		return;
	}
	if (!wl_wlif_is_wps_possible(i5_bss->ifname)) {
		WBD_DEBUG("%s:WPS is not possible\n", i5_bss->ifname);
		return;
	}

	wl_wlif_get_wps_state(i5_bss->ifname, tmp, sizeof(tmp));
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "wps_state", tmp, "2");
		wbd_slave_fill_param_to_config_file(fp, "wps_independent", "", "1");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set wps_state \"%s\"",
			i5_bss->ifname, tmp[0] == '\0' ? "2" : tmp);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	if (nvram_match("wps_aplockdown", "1") || nvram_match("wps_wer_mode", "deny")) {
		if (fp) {
			wbd_slave_fill_param_to_config_file(fp, "ap_setup_locked", "1", "");
		} else {
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set ap_setup_locked 1",
				i5_bss->ifname);
			WBD_INFO("%s\n", cmd);
			system(cmd);
		}
	}

	strptr = blanket_nvram_prefix_safe_get(NULL, "wps_device_name");
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "device_name", strptr, "BroadcomAP");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set device_name \"%s\"",
			i5_bss->ifname, (strptr && strptr[0] != '\0') ? strptr : "BroadcomAP");
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	strptr = blanket_nvram_prefix_safe_get(NULL, "wps_mfstring");
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "manufacturer", strptr, "Broadcom");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set manufacturer \"%s\"",
			i5_bss->ifname, (strptr && strptr[0] != '\0') ? strptr : "Broadcom");
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	strptr = blanket_nvram_prefix_safe_get(NULL, "wps_modelname");
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "model_name", strptr, "Broadcom");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set model_name \"%s\"",
			i5_bss->ifname, (strptr && strptr[0] != '\0') ? strptr : "Broadcom");
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	strptr = blanket_nvram_prefix_safe_get(NULL, "wps_modelnum");
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "model_number", strptr, "1234");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set model_number \"%s\"",
			i5_bss->ifname, (strptr && strptr[0] != '\0') ? strptr : "1234");
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	strptr = blanket_nvram_prefix_safe_get(NULL, "boardnum");
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "serial_number", strptr, "267");
		wbd_slave_fill_param_to_config_file(fp, "os_version", "", "134217728");
		wbd_slave_fill_param_to_config_file(fp, "device_type", "", "6-0050F204-1");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set serial_number \"%s\"",
			i5_bss->ifname, (strptr && strptr[0] != '\0') ? strptr : "267");
		WBD_INFO("%s\n", cmd);
		system(cmd);

		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set os_version \"134217728\"",
			i5_bss->ifname);
		WBD_INFO("%s\n", cmd);
		system(cmd);
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set device_type \"6-0050F204-1\"",
			i5_bss->ifname);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	bzero(tmp, sizeof(tmp));
	skip_pin = wl_wlif_get_wpsconfig_method("wps_config_method", tmp, sizeof(tmp));
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "config_methods", tmp,
			"label display push_button keypad");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set config_methods \"%s\"",
			i5_bss->ifname, tmp[0] == '\0' ? "label display push_button keypad" : tmp);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	if (!skip_pin) {
		unsigned char rand_bytes[HAPD_WPS_DEVICE_PIN_LEN];
		/* Generate random bytes and compute the checksum */
		RAND_bytes(rand_bytes, sizeof(rand_bytes));

		bzero(tmp, sizeof(tmp));
		wl_wlif_get_wps_device_pin("wps_device_pin", rand_bytes, tmp, sizeof(tmp));
		if (fp) {
			wbd_slave_fill_param_to_config_file(fp, "ap_pin", tmp, "");
		} else {
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set ap_pin \"%s\"",
					i5_bss->ifname, tmp);
			WBD_INFO("%s\n", cmd);
			system(cmd);
		}
	}

	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "wps_cred_processing", "", "2");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set wps_cred_processing 2",
			i5_bss->ifname);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	strptr = NULL;
	if (WBD_BAND_TYPE_LAN_5G(i5_ifr->band)) {
		strptr = "a";
		bss = wbd_ds_get_i5_bss_in_device_for_band_and_ssid(i5_dev,
			WBD_BAND_LAN_2G, &i5_bss->ssid, NULL);
	} else if (WBD_BAND_TYPE_LAN_2G(i5_ifr->band)) {
		strptr = "g";
		bss = wbd_ds_get_i5_bss_in_device_for_band_and_ssid(i5_dev,
			WBD_BAND_LAN_5G, &i5_bss->ssid, NULL);
	}
	if (strptr) {
		if (fp) {
			wbd_slave_fill_param_to_config_file(fp, "wps_rf_bands",
				bss ? "ag" : strptr, "");
		} else {
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set wps_rf_bands \"%s\"",
				i5_bss->ifname, bss ? "ag": strptr);
			WBD_INFO("%s\n", cmd);
			system(cmd);
		}
	}

	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "upnp_iface",
			wbd_slave_find_bss_bridge_from_lan_ifnames(i5_bss->ifname), "");
		wbd_slave_fill_param_to_config_file(fp, "friendly_name", "", "WPS Access Point");
		wbd_slave_fill_param_to_config_file(fp, "eap_server", "", "1");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set upnp_iface \"%s\"",
			i5_bss->ifname, wbd_slave_find_bss_bridge_from_lan_ifnames(i5_bss->ifname));
		WBD_INFO("%s\n", cmd);
		system(cmd);

		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set friendly_name "
			"\"WPS Access Point\"", i5_bss->ifname);
		WBD_INFO("%s\n", cmd);
		system(cmd);

		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set eap_server 1", i5_bss->ifname);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	snprintf(prefix, sizeof(prefix), "%s_", i5_bss->ifname);
	strptr = blanket_nvram_prefix_safe_get(prefix, "wps_cred_add_sae");
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "wps_cred_add_sae", strptr, "0");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set wps_cred_add_sae \"%s\"",
			i5_bss->ifname, (strptr && strptr[0] != '\0') ? strptr : "0");
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	wbd_slave_update_wps_bh_ssid(i5_bss, fp);
	wbd_slave_update_wps_bh_wpa_psk(i5_bss, fp);
}

/* Write DPP configuration to hapd.conf file. If file pointer provided is NULL set it using CLI */
static void
wbd_slave_update_hapd_dpp_config(i5_dm_bss_type *i5_bss, FILE *fp, char *prefix)
{
	char cmd[WBD_MAX_BUF_512] = {0};
	char *strptr;

	strptr = blanket_nvram_prefix_safe_get(prefix, "dpp_connector");
	if (strptr && strptr[0] != '\0') {
		if (fp) {
			wbd_slave_fill_param_to_config_file(fp, "dpp_connector", strptr, "");
		} else {
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set dpp_connector %s",
				i5_bss->ifname, strptr);
			WBD_INFO("%s\n", cmd);
			system(cmd);
		}
	}

	strptr = blanket_nvram_prefix_safe_get(prefix, "dpp_csign");
	if (strptr && strptr[0] != '\0') {
		if (fp) {
			wbd_slave_fill_param_to_config_file(fp, "dpp_csign", strptr, "");
		} else {
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set dpp_csign %s",
				i5_bss->ifname, strptr);
			WBD_INFO("%s\n", cmd);
			system(cmd);
		}
	}

	strptr = blanket_nvram_prefix_safe_get(prefix, "dpp_netaccess_key");
	if (strptr && strptr[0] != '\0') {
		if (fp) {
			wbd_slave_fill_param_to_config_file(fp, "dpp_netaccesskey", strptr, "");
		} else {
			snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set dpp_netaccesskey %s",
				i5_bss->ifname, strptr);
			WBD_INFO("%s\n", cmd);
			system(cmd);
		}
	}

	strptr = blanket_nvram_prefix_safe_get(prefix, "dpp_pfs");
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "dpp_pfs", strptr, "0");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set dpp_pfs \"%s\"",
			i5_bss->ifname, (strptr && strptr[0] != '\0') ? strptr : "0");
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "dpp_mud_url", NULL,
			"https://example.com/mud");
	} else {
		snprintf(cmd, sizeof(cmd),
			"hostapd_cli -i %s set dpp_mud_url https://example.com/mud",
			i5_bss->ifname);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}
}

/* Update r0kh and r1kh settings for fbt */
static int
wbd_slave_update_r0kh_r1kh_settings(char *ifname, FILE *fp)
{
	char *cmd, *buf;
	int cmd_sz = WBD_MAX_BUF_8192 + WBD_MAX_BUF_256, buf_sz = WBD_MAX_BUF_8192;
	int ret = WBDE_OK;

	buf = (char*)wbd_malloc(buf_sz, &ret);
	if (!buf) {
		WBD_ERROR("Failed to allocate %d bytes of buffer to fetch r0kh and r1kh settings\n",
			buf_sz);
		return ret;
	}

	cmd = (char*)wbd_malloc(cmd_sz, &ret);
	if (!cmd) {
		WBD_ERROR("Failed to allocate %d bytes of buffer to update fbt settings "
			"to hostapd\n", cmd_sz);
		free(buf);
		return ret;
	}

	wl_wlif_prepare_r0kh_string(ifname, buf, buf_sz);
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "r0kh", buf, "");
	} else {
		snprintf(cmd, cmd_sz, "hostapd_cli -i %s set r0kh \"%s\"", ifname, buf);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	wl_wlif_prepare_r1kh_string(ifname, buf, buf_sz);
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "r1kh", buf, "");
	} else {
		snprintf(cmd, cmd_sz, "hostapd_cli -i %s set r1kh \"%s\"", ifname, buf);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	free(buf);
	free(cmd);

	return ret;
}

/* Write FBT configuration to hapd.conf file. If file pointer provided is NULL set it using CLI */
static void
wbd_slave_update_hapd_fbt_config(char* ifname, FILE *fp)
{
	char vif_prefix[IFNAMSIZ+18] = {0};
	char tmp[WBD_MAX_BUF_256] = {0};
	char cmd[WBD_MAX_BUF_512] = {0};
	char *strptr;
	unsigned short mdid;
	unsigned char ea[ETHER_ADDR_LEN] = {0};

	snprintf(vif_prefix, sizeof(vif_prefix), "%s_", ifname);
	mdid = (unsigned short)blanket_get_config_val_int(vif_prefix, NVRAM_FBT_MDID, 0);
	/* swap the bytes and 2 octet MDID as hex string */
	snprintf(tmp, sizeof(tmp), "%04x", bcmswap16(mdid));
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "mobility_domain", tmp, "");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set mobility_domain \"%s\"",
			ifname, tmp);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	strptr = blanket_nvram_prefix_safe_get(vif_prefix, "r0kh_id");
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "nas_identifier", strptr, "");
	} else if (strptr && strptr[0] != '\0') {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set nas_identifier \"%s\"",
			ifname, strptr);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	ether_atoe(blanket_nvram_prefix_safe_get(vif_prefix, "r1kh_id"), ea);
	snprintf(tmp, sizeof(tmp), "%02x%02x%02x%02x%02x%02x",
		ea[0], ea[1], ea[2], ea[3], ea[4], ea[5]);
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "r1_key_holder", tmp, "");
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set r1_key_holder \"%s\"",
			ifname, tmp);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	strptr = blanket_nvram_prefix_safe_get(vif_prefix, "fbt_reassoc_time");
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "reassociation_deadline", strptr, "1000");
	} else if (strptr && strptr[0] != '\0') {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set reassociation_deadline \"%s\"",
			ifname, strptr);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	strptr = blanket_nvram_prefix_safe_get(vif_prefix, "fbtoverds");
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "ft_over_ds", strptr, "");
	} else if (strptr && strptr[0] != '\0') {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set ft_over_ds \"%s\"",
			ifname, strptr);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

	(void)wbd_slave_update_r0kh_r1kh_settings(ifname, fp);

	strptr = blanket_nvram_prefix_safe_get(vif_prefix, "fbt_generate_local");
	if (fp) {
		wbd_slave_fill_param_to_config_file(fp, "ft_psk_generate_local", strptr, "0");
		wbd_slave_fill_param_to_config_file(fp, "pmk_r1_push", "", "1");
	} else if (strptr && strptr[0] != '\0') {
		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set ft_psk_generate_local \"%s\"",
			ifname, strptr);
		WBD_INFO("%s\n", cmd);
		system(cmd);

		snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set pmk_r1_push 1", ifname);
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}
}

/* Find bridge name of a BSS from lanX_ifnames */
char *wbd_slave_find_bss_bridge_from_lan_ifnames(char *ifname)
{
	char lanX_ifnames[NVRAM_MAX_PARAM_LEN];
	int i;
	char tmp[WBD_MAX_BUF_256] = {0};

	for (i = 0; i < WLIFU_MAX_NO_BRIDGE; ++i) {
		if (i == 0) {
			snprintf(lanX_ifnames, sizeof(lanX_ifnames), "lan_ifnames");
		} else {
			snprintf(lanX_ifnames, sizeof(lanX_ifnames), "lan%d_ifnames", i);
		}
		if (find_in_list(nvram_safe_get(lanX_ifnames), ifname)) {
			break;
		}
	}

	if (i >= WLIFU_MAX_NO_BRIDGE) {
		WBD_ERROR("Interface %s present in wbd_ifnames but "
			"not found in any of lanX_ifnames\n", ifname);
		i = 0;
	}
	if (i == 0) {
		snprintf(tmp, sizeof(tmp), "lan_ifname");
	} else {
		snprintf(tmp, sizeof(tmp), "lan%d_ifname", i);
	}
	return nvram_safe_get(tmp);
}

/* Function to create hapd.conf file for a BSS */
static int
wbd_slave_create_hapd_config_file(char *filename, i5_dm_bss_type *i5_bss)
{
	FILE *fp = NULL;
	i5_dm_interface_type *i5_ifr = (i5_dm_interface_type *)WBD_I5LL_PARENT(i5_bss);
	char tmp[WBD_MAX_BUF_256] = {0};
	wl_country_t country = {0};
	char vif_prefix[IFNAMSIZ+18] = {0};
	int akm = 0;
	bool sae_only;
	int int_val;
	i5_frcd_inact_main_t *frcd_inact_main = NULL;
	i5_dm_interface_type *i5_ifr_main = NULL;
	bool dummy_bss = FALSE;
	WBD_ENTER();

	WBD_INFO("Create hostapd conf file %s\n", filename);

	/* For the forced inactive main, wbd_slave creates a dummy BSS to bringup the hostapd.
	 * This dummy BSS is not part of the interface list in the IEEE1905 datamodel.
	 * Here wbd_slave get's i5_ifr by getting the parent of i5_bss, as it is not part
	 * of interface list, i5_ifr will be NULL. So, if i5_ifr is NULL means it is
	 * called for adding a dummy BSS to hostapd.
	 */
	if (!i5_ifr) {
		i5_ifr_main = i5DmFindMainMLOLinkInterface();
		frcd_inact_main = i5DmFindForcedInactiveMain(i5_bss->ifname);

		if (i5_ifr_main && frcd_inact_main) {
			/* Dummy BSS is created only on MAIN interface,
			 * so pass the i5_ifr as MAIN interface
			 */
			i5_ifr = i5_ifr_main;
			dummy_bss = TRUE;
		} else {
			WBD_ERROR("failed to get i5_ifr for [%s]\n", i5_bss->ifname);
			return -1;
		}
	}

	fp = fopen(filename, "w");
	if (fp == NULL) {
		WBD_ERROR("failed to open the file %s \n", filename);
		return -1;
	}

	fprintf(fp, "## General configurations\n");
	fprintf(fp, "driver=nl80211\n");
	fprintf(fp, "ctrl_interface_group=0\n");
	fprintf(fp, "## Interface configurations\n");

	wbd_slave_fill_param_to_config_file(fp, "interface", i5_bss->ifname, "eth0");
	wbd_ether_etoa(i5_bss->BSSID, tmp);
	wbd_slave_fill_param_to_config_file(fp, "bssid", tmp, "00:00:00:00:00:00");

	wbd_slave_fill_param_to_config_file(fp, "hw_mode",
		CHSPEC_IS2G(i5_ifr->chanspec) ? "g" : "a", "g");

	snprintf(tmp, sizeof(tmp), "%d", wf_chspec_ctlchan(i5_ifr->chanspec));
	wbd_slave_fill_param_to_config_file(fp, "channel", tmp, "11");

	blanket_get_country(i5_ifr->ifname, &country);
	snprintf(tmp, sizeof(tmp), "%c%c", country.ccode[0], country.ccode[1]);
	wbd_slave_fill_param_to_config_file(fp, "country_code", tmp, "US");

	wbd_slave_fill_param_to_config_file(fp, "ieee80211d", "", "1");
	wbd_slave_fill_param_to_config_file(fp, "ieee80211h", "", "1");

	snprintf(tmp, sizeof(tmp), "%d", blanket_get_config_val_int(i5_ifr->prefix, "bcn", 100));
	wbd_slave_fill_param_to_config_file(fp, "beacon_int", tmp, "100");

	wbd_slave_fill_param_to_config_file(fp, "bridge",
		wbd_slave_find_bss_bridge_from_lan_ifnames(i5_bss->ifname), "br0");

	wbd_slave_fill_param_to_config_file(fp, "dtim_period",
		blanket_nvram_prefix_safe_get(i5_ifr->prefix, "dtim"), "2");
	wbd_slave_fill_param_to_config_file(fp, "ctrl_interface", "", "/var/run/hostapd");
	wbd_slave_fill_param_to_config_file(fp, "ssid", (char *)i5_bss->ssid.SSID, "Broadcom");

	snprintf(vif_prefix, sizeof(vif_prefix), "%s_", i5_bss->ifname);
	int_val = blanket_get_config_val_int(vif_prefix, NVRAM_AUTH, 0);
	wbd_slave_fill_param_to_config_file(fp, "auth_algs", int_val ? "2" : "1", "1");

	wbd_slave_fill_param_to_config_file(fp, "ap_isolate",
		blanket_nvram_prefix_safe_get(vif_prefix, NVRAM_ISOLATE), "0");
	wbd_slave_fill_param_to_config_file(fp, "ignore_broadcast_ssid",
		blanket_nvram_prefix_safe_get(vif_prefix, NVRAM_CLOSED), "0");

	wbd_slave_set_akm_and_mfp_to_hostapd(i5_bss, i5_ifr, fp, &akm);
	if (akm != HAPD_AKM_OPEN) {
		wbd_slave_fill_param_to_config_file(fp, "wpa_group_rekey",
			blanket_nvram_prefix_safe_get(vif_prefix, "wpa_gtk_rekey"), "0");
		wbd_slave_fill_param_to_config_file(fp, "wpa_ptk_rekey",
			blanket_nvram_prefix_safe_get(vif_prefix, "wpa_ptk_rekey"), "0");
		wbd_slave_fill_param_to_config_file(fp, "wpa_pairwise_update_count",
			blanket_nvram_prefix_safe_get(vif_prefix, "wpa_pairwise_retries"), "4");
		wbd_slave_fill_param_to_config_file(fp, "dot11RSNAConfigPMKLifetime",
			blanket_nvram_prefix_safe_get(vif_prefix, "wpa_pmk_lifetime"), "");

		sae_only = ((akm == HAPD_AKM_WPA3_SAE) || (akm == HAPD_AKM_WPA3_SAE_EXT) ||
			(akm == (HAPD_AKM_WPA3_SAE | HAPD_AKM_WPA3_SAE_EXT)));
		wbd_slave_fill_param_to_config_file(fp, sae_only ? "sae_password": "wpa_passphrase",
			blanket_nvram_prefix_safe_get(vif_prefix, "wpa_psk"), NULL);

		if (akm & (HAPD_AKM_WPA3_SAE | HAPD_AKM_WPA3_SAE_FT |
			HAPD_AKM_WPA3_SAE_EXT | HAPD_AKM_WPA3_SAE_FT_EXT)) {
			wbd_slave_fill_param_to_config_file(fp, "sae_require_mfp", "1", "");
			wbd_slave_fill_param_to_config_file(fp, "sae_anti_clogging_threshold",
				blanket_nvram_prefix_safe_get(vif_prefix,
					"sae_anti_clog_threshold"), "5");
			wbd_slave_fill_param_to_config_file(fp, "sae_sync",
				blanket_nvram_prefix_safe_get(vif_prefix, "sae_sync"), "5");
			wbd_slave_fill_param_to_config_file(fp, "sae_groups",
				blanket_nvram_prefix_safe_get(vif_prefix, "sae_groups"), "19");
			wbd_slave_fill_param_to_config_file(fp, "sae_pwe",
				blanket_nvram_prefix_safe_get(vif_prefix, "sae_pwe"), "0");
		}

		if (hapd_fbt_enabled(i5_bss->ifname)) {
			wbd_slave_update_hapd_fbt_config(i5_bss->ifname, fp);
		}
	}
	wbd_slave_fill_param_to_config_file(fp, "disable_dgaf", "", "0");
	wbd_slave_fill_param_to_config_file(fp, "hs20_deauth_req_timeout",
		blanket_nvram_prefix_safe_get(vif_prefix, "hs20_deauth_req_timeout"), "0");
	wbd_slave_fill_param_to_config_file(fp, "osen", "", "0");

	/* Not required for forced inactive main to set wps config */
	if (!dummy_bss) {
		wbd_slave_update_hapd_wps_config(i5_bss, fp);
	}
	wbd_slave_set_map_bss_type(i5_bss->ifname, i5_bss->mapFlags, fp);

	int_val = blanket_get_config_val_int(vif_prefix, "wme_bss_disable", 0);
	wbd_slave_fill_param_to_config_file(fp, "wmm_enabled", (int_val == 1)  ? "0" : "1", "0");
	int_val = blanket_get_config_val_int(vif_prefix, "bss_bcn_disabled", 0);
	wbd_slave_fill_param_to_config_file(fp, "start_disabled", (int_val == 1)  ? "1" : "0", "1");

	if (akm & HAPD_AKM_WPA3_DPP) {
		wbd_slave_update_hapd_dpp_config(i5_bss, fp, vif_prefix);
	}

	wbd_slave_fill_param_to_config_file(fp, "dpp_configurator_connectivity",
		blanket_nvram_prefix_safe_get(vif_prefix, "dpp_configurator_connectivity"), "0");

	/* Not required for forced inactive main for dpp config */
	if (!dummy_bss) {
		wbd_slave_update_dpp_controller_config(i5_bss, fp);
	}
	wbd_slave_fill_param_to_config_file(fp, "dpp_name",
		blanket_nvram_prefix_safe_get(vif_prefix, "dpp_name"), "SmartMesh_Agent");
	wbd_slave_fill_param_to_config_file(fp, "beacon_prot",
		blanket_nvram_prefix_safe_get(vif_prefix, "beacon_prot"), "0");
	wbd_slave_fill_param_to_config_file(fp, "ocv",
		blanket_nvram_prefix_safe_get(vif_prefix, "ocv"), "0");
	wbd_slave_fill_param_to_config_file(fp, "spp_amsdu", "", "0");
	wbd_slave_fill_param_to_config_file(fp, "transition_disable",
		blanket_nvram_prefix_safe_get(vif_prefix, "transition_disable"), "0");
	wbd_slave_fill_param_to_config_file(fp, "ft_rrb_lo_sock",
		blanket_nvram_prefix_safe_get(vif_prefix, "ft_rrb_lo_sock"), "1");

	/* Set MLO if link id and mld_unit valid and mld_unit is not pseudo MLO(255) */
	if (i5_ifr->link_id >= 0) {
		snprintf(tmp, sizeof(tmp), "%d", i5_ifr->link_id);
		wbd_slave_fill_param_to_config_file(fp, "link_id", tmp, "");
		snprintf(tmp, sizeof(tmp), "%d", i5_bss->mld_unit);
		wbd_slave_fill_param_to_config_file(fp, "mld_unit", tmp, "");
		wbd_slave_fill_param_to_config_file(fp, "ieee80211be", "1", "");
	}

	wbd_slave_fill_param_to_config_file(fp, "mlo_aff_link_kde", "0", "");
	wbd_slave_fill_param_to_config_file(fp, "urnm_mfpr", "0", "");

	fclose(fp);

	WBD_EXIT();
	return 0;
}

/* Helper fn to reload hostapd after configuration changes */
void
wbd_slave_update_bss_config_to_hostapd()
{
	int ret = WBDE_OK, reloaded = 0;
	i5_dm_device_type *device;
	i5_dm_interface_type *ifr;
	i5_dm_interface_type *main_ifr = NULL;
	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_DEVICE(device, &ret);

	/* First Do reload on MAIN interface */
	main_ifr = i5DmFindMainMLOLinkInterface();
	if (main_ifr) {
		reloaded |= wbd_slave_hostapd_reload(device, main_ifr);
	}

	/* Do reload on Aux After doing it on Main */
	foreach_i5glist_item(ifr, i5_dm_interface_type, device->interface_list) {

		if (ifr == main_ifr) {
			continue;
		}

		reloaded |= wbd_slave_hostapd_reload(device, ifr);
	}

	/* To be Removed : Once FW has logic to Sync All BSS UP */
	if (reloaded) {
		wbd_blanket_util_enable_disable_all_bss(1,
			(IEEE1905_MAP_FLAG_FRONTHAUL | IEEE1905_MAP_FLAG_BACKHAUL));
	}

end:
	WBD_EXIT();
}

/* Function to check if hostpad is running for the given interface. If running retruns
 * the subunit (0 if primary) of the BSS on which it is started. returns -1 if not running.
 * Updates hostapd_pid with the pid of hostapd running for the given interface.
 */
static int
wbd_slave_get_hostapd_interface_subunit(char *ifname, int *hostapd_pid)
{
	DIR *dir;
	struct dirent *ent;
	char path[WBD_MAX_BUF_512];
	FILE *fp = NULL;
	char *pStr = NULL, *pStrTmp = NULL;
	char cmdline[WBD_MAX_BUF_512] = {0};
	bool bFound = FALSE;
	int subunit = 0;
	WBD_ENTER();

	dir = opendir("/proc");
	if (dir == NULL) {
		WBD_ERROR("Err: %s fail to open /proc\n", __FUNCTION__);
		return -1;
	}

	/* loops over all dir entries in /proc */
	while (NULL != (ent = readdir(dir))) {
		/* proceed only when dir name is a number, i.e., pid */
		if (strlen(ent->d_name) != strspn(ent->d_name, "0123456789"))
			continue;

		/* open file /proc/<pid>/cmdline */
		snprintf(path, sizeof(path), "/proc/%s/cmdline", ent->d_name);
		fp = fopen(path, "r");
		if (!fp) {
			continue;
		}

		/* read from the file /proc/<pid>/cmdline */
		bzero(cmdline, sizeof(cmdline));
		if (fgets(cmdline, sizeof(cmdline), fp) != NULL) {
			/* go further only if the process name is 'hostapd' */
			if (strncmp(cmdline, "hostapd", sizeof(cmdline))) {
				fclose(fp);
				continue;
			}

			pStr = cmdline;

			/*
			 * cmdline holds command-line arguments of process seperated by
			 * null byte '\0', loop on each argument here.
			 */
			while (TRUE) {
				if ((pStr >= (cmdline + sizeof(cmdline))) || (*pStr == '\0'))
					break;

				/* keep skipping to the next argument till the one for
				 * hostapd config filename.
				 */
				if (!strstr(pStr, ".conf")) {
					pStr += strlen(pStr);
					/* skip '\0' */
					++pStr;
				} else {
					/* proceed if config filename has wl<radio_num> in it */
					pStrTmp = strstr(pStr, ifname);
					if (!pStrTmp) {
						pStr += strlen(pStr);
						++pStr;
						continue;
					}

					bFound = TRUE;
					pStr = pStrTmp + strlen(ifname);
					/*
					 * hostapd config filename is wlx_hapd.conf or
					 * wlx.y_hapd.conf, pStr points to the character after
					 * wl<radio_num> must be a '.' or '_'. If '.' get subunit
					 */
					if (*pStr == '.') {
						++pStr;
						pStrTmp = strstr(pStr, "_");
						if (pStrTmp) {
							*pStrTmp = '\0';
							subunit = strtoul(pStr, NULL, 0);
						}
					}
					if (hostapd_pid) {
						*hostapd_pid = atoi(ent->d_name);
					}
					break;
				}
			}
		}
		fclose(fp);
		if (bFound) {
			break;
		}
	}
	closedir(dir);

	WBD_EXIT();

	return bFound ? subunit : -1;
}

/* Get hostapd debug and logfile options */
static void
wbd_slave_get_hapd_options(char *ifname, bool *dbg_enabled, bool *logfile_enabled)
{
	char nv_name[WBD_MAX_BUF_128] = {0};
	WBD_ENTER();

	snprintf(nv_name, sizeof(nv_name), "%s_hapd_dbg", ifname);
	if (nvram_match(nv_name, "1")) {
		*dbg_enabled = TRUE;
	} else if (nvram_match(nv_name, "2")) {
		*logfile_enabled = TRUE;
	} else if (nvram_match(nv_name, "3")) {
		*dbg_enabled = TRUE;
		*logfile_enabled = TRUE;
	}
	WBD_EXIT();
}

/* Add debug and logfile options to hostapd command line */
static void
wbd_slave_add_hapd_options(char *ifname, char *cmd, int *rem_len)
{
	char cmd1[WBD_MAX_BUF_256] = {0};
	bool dbg_enabled = FALSE, logfile_enabled = FALSE;
	WBD_ENTER();

	wbd_slave_get_hapd_options(ifname, &dbg_enabled, &logfile_enabled);
	if (logfile_enabled) {
		snprintf(cmd1, sizeof(cmd1), "-f /tmp/%s_hapd.log ", ifname);
		if (*rem_len > (strlen(cmd1) + 2)) {
			strncat(cmd, cmd1, *rem_len);
			*rem_len -= strlen(cmd1);
		}
	}
	if (dbg_enabled) {
		/* Size of -dd  and & */
		if (*rem_len > sizeof("-dd ") + 2) {
			strncat(cmd, "-dd ", *rem_len);
			*rem_len -= sizeof("-dd ");
		}
	}
	if (!(dbg_enabled || logfile_enabled)) {
		if (*rem_len > 3) {
			strncat(cmd, "-B", *rem_len);
			*rem_len -= 3;
		}
	}

	if (*rem_len > 2) {
		strncat(cmd, "&", *rem_len);
	}
	WBD_EXIT();
}

/* Function to create virtual interface using iw command and set its MLD */
static void
wbd_slave_create_virtual_interface(char *ifname, i5_dm_bss_type *i5_bss, uint8 *mld_nlinks)
{
	char bssid[WBD_MAX_BUF_64] = {0};
	char tmp[WBD_MAX_BUF_256] = {0};
	char bss_prefix[WBD_MAX_BUF_32] = {0};
	int akm = 0, mfp;
	int forced_inactive_main;

	wbd_info_t *info = wbd_get_ginfo();

	WBD_ENTER();

	snprintf(bss_prefix, sizeof(bss_prefix), "%s_", i5_bss->ifname);

	/* Create the interface using iw command */
	wbd_ether_etoa(i5_bss->BSSID, bssid);
	snprintf(tmp, sizeof(tmp), "iw dev %s interface add %s type __ap addr %s",
		ifname, i5_bss->ifname, bssid);
	WBD_INFO("Creating bss using iw. Command[%s]\n", tmp);
	system(tmp);

	snprintf(tmp, sizeof(tmp), "brctl delif %s %s",
		nvram_safe_get("lan_ifname"), i5_bss->ifname);
	WBD_INFO("%s\n", tmp);
	system(tmp);

	snprintf(tmp, sizeof(tmp), "brctl addif %s %s",
		wbd_slave_find_bss_bridge_from_lan_ifnames(i5_bss->ifname), i5_bss->ifname);
	WBD_INFO("%s\n", tmp);
	system(tmp);

	info->wbd_slave->flags |= WBD_BKT_SLV_FLAGS_EAPD_RELOAD;

	/* Read NVRAM, and Set Generic IOVARs for new BSS */
	hapd_wpasupp_get_security_details(i5_bss->ifname, &akm);
	mfp = wl_wlif_find_out_mfp_cap(akm, blanket_get_config_val_int(
		bss_prefix, NVRAM_MFP, HAPD_MFP_OFF));
	WBD_INFO("%s: SET IOVAR mfp=%d\n", i5_bss->ifname, mfp);
	blanket_iovar_setint(i5_bss->ifname, "mfp", mfp);

	/* If MLO is disabled, then set bss_mlo_mode and bssehtmode IOVAR to remove ML IE
	 * and EHT IE
	 */
	if (!I5_BSS_IS_MLO_ENAB(i5_bss) && !I5_BSS_IS_PSEUDO_MLO_ENAB(i5_bss)) {
		if (blanket_get_config_val_int(bss_prefix, NVRAM_BSS_MLO_MODE, 1) == 0) {
			WBD_INFO("%s: Disabling MLO (bss_mlo_mode=0)\n", i5_bss->ifname);
			blanket_iovar_setint(i5_bss->ifname, "bss_mlo_mode", 0);
		}
		if (blanket_get_config_val_int(bss_prefix, NVRAM_EHT_BSSEHTMODE, 1) == 0) {
			WBD_INFO("%s: Disabling EHT (bssehtmode=0)\n", i5_bss->ifname);
			blanket_iovar_setint(i5_bss->ifname, "bssehtmode", 0);
		}
	}

	forced_inactive_main = blanket_get_config_val_int(bss_prefix, NVRAM_FORCED_INACTIVE, 0);

	blanket_iovar_setint(i5_bss->ifname, "rrm", (1 << DOT11_RRM_CAP_BCN_PASSIVE) |
		(1 << DOT11_RRM_CAP_BCN_ACTIVE) | (1 << DOT11_RRM_CAP_NEIGHBOR_REPORT));
	blanket_set_wmf_bss_enable(i5_bss->ifname, blanket_get_config_val_int(
		bss_prefix, "wmf_bss_enable", 0));

	if (i5_bss->mld_unit < 0) {
		goto end;
	}
	WBD_INFO("BSS[%s] MLD unit[%d] MLD number of links[%d] forced inactive main[%d]\n",
		i5_bss->ifname, i5_bss->mld_unit, mld_nlinks[i5_bss->mld_unit],
		forced_inactive_main);

	/* Set the mld unit number. primary will be 0. So start from 1 */
	blanket_iovar_setint(i5_bss->ifname, "mld_unit", i5_bss->mld_unit);
	blanket_iovar_setint(i5_bss->ifname, "mld_nlinks", mld_nlinks[i5_bss->mld_unit]);

	/* In the bss if forced inactive main nvram is already set. Apply the iovar to set
	 * the forced inactive main value to the bss
	 */
	if (forced_inactive_main) {
		blanket_iovar_setint(i5_bss->ifname, "forced_inactive", 1);
		WBD_INFO("Set IOVAR ifname[%s]: %s%s\n",
			i5_bss->ifname, bss_prefix, NVRAM_FORCED_INACTIVE);
	}

end:
	WBD_EXIT();
}

/* Function To (re)start hostapd for (single instance for all interfaces) */
static int
wbd_slave_restart_hostapd()
{
	i5_dm_device_type *self_dev = NULL;
	i5_dm_interface_type *iter_ifr = NULL, *main_ifr = NULL;
	i5_dm_bss_type *i5_bss = NULL;
	char cmd[WBD_MAX_BUF_512] = {0};
	char cmd1[WBD_MAX_BUF_256] = {0};
	int rem_len;
	int ret = 0;
	int count, hostapd_pid;
	WBD_ENTER();

	self_dev = i5DmGetSelfDevice();
	/* Mark all the BSSes as not added to hostapd. Additionally mark if any interface can be
	 * used to start the hostapd. Kill existing hostapd process if it is running for any ifr.
	 */
	foreach_i5glist_item(iter_ifr, i5_dm_interface_type, self_dev->interface_list) {
		if (!I5_IS_IFR_WIRELESS(iter_ifr->flags)) {
			continue;
		}
		foreach_i5glist_item(i5_bss, i5_dm_bss_type, iter_ifr->bss_list) {
			I5_BSS_UNSET_BSS_ADDED_TO_HAPD(i5_bss);
			I5_BSS_UNSET_RELOAD_HAPD(i5_bss);
			if (!strncmp(iter_ifr->ifname, i5_bss->ifname, sizeof(iter_ifr->ifname))) {
				I5_IFR_SELF_SET_HAPD_STARTUP_CANDIDATE(iter_ifr->self_data);
			}
		}
		hostapd_pid = -1;
		(void)wbd_slave_get_hostapd_interface_subunit(iter_ifr->ifname, &hostapd_pid);
		if (hostapd_pid > 0) {
			snprintf(cmd, sizeof(cmd), "kill -s %d %d", SIGTERM, hostapd_pid);
			WBD_INFO("Stopping hostapd running for %s cmd [%s]\n",
				iter_ifr->ifname, cmd);
			system(cmd);
			/* Hostapd deinit takes some time to cleanup. Wait for max 2 seconds before
			 * starting the new instance of hostapd to avoid errors.
			 */
			count = 0;
			while (count++ < WBD_N_RETRIES) {
				if (wbd_slave_get_hostapd_interface_subunit(iter_ifr->ifname,
					NULL) < 0) {
					break;
				}
				usleep(WBD_GET_HOSTAPD_PROC_STATUS_GAP * 1000);
			}
		}
	}

	/* Preparing the command line for starting hostpad. Use the first BSS as the control
	 * interface. Create a virtual interface for it. Prepare hapd.conf file for the BSS and
	 * start hostapd. If there are more BSSes to be added, it can be added using hostapd_cli
	 * command. It is done in wbd_slave_add_new_bss_to_hostapd
	 */
	rem_len = sizeof(cmd);
	snprintf(cmd, rem_len, "hostapd");
	rem_len -= strlen(cmd);
	foreach_i5glist_item(iter_ifr, i5_dm_interface_type, self_dev->interface_list) {
		if (!I5_IS_IFR_WIRELESS(iter_ifr->flags)) {
			continue;
		}
		if (I5_IFR_IS_MAIN_LINK(iter_ifr)) {
			main_ifr = iter_ifr;
		}

		foreach_i5glist_item(i5_bss, i5_dm_bss_type, iter_ifr->bss_list) {
			char filename[WBD_MAX_BUF_64] = {0};
			if (I5_IFR_SELF_IS_HAPD_STARTUP_CANDIDATE(iter_ifr->self_data)) {
				if (!strncmp(iter_ifr->ifname, i5_bss->ifname,
					sizeof(iter_ifr->ifname))) {
					WBD_INFO("Interface/bss[%s/%s] self flags [0x%x] is "
						"selected to start hostapd process. Bring it down "
						"before starting hostapd. Successful execution of "
						"hostapd will bring it up\n", iter_ifr->ifname,
						i5_bss->ifname, iter_ifr->self_data->self_flags);
					// Bring down radio before starting hostapd to avoid errors
					blanket_bss_disable(i5_bss->ifname, 0);
				} else {
					WBD_INFO("Interface[%s] self flags [0x%x] will be used to "
						"start hostapd process. Skip bss[%s]\n",
						iter_ifr->ifname, iter_ifr->self_data->self_flags,
						i5_bss->ifname);
					continue;
				}
			}

			wbd_slave_create_virtual_interface(iter_ifr->ifname,
				i5_bss, self_dev->mld_nlinks);

			snprintf(filename, sizeof(filename), "/tmp/%s_hapd.conf", i5_bss->ifname);
			wbd_slave_create_hapd_config_file(filename, i5_bss);

			snprintf(cmd1, sizeof(cmd1), " %s ", filename);
			if (rem_len > (strlen(cmd1) + 2)) {
				strncat(cmd, cmd1, rem_len);
				rem_len -= strlen(cmd1);
			}
			I5_BSS_SET_BSS_ADDED_TO_HAPD(i5_bss);
			break;
		}
		I5_IFR_SELF_CLR_HAPD_STARTUP_CANDIDATE(iter_ifr->self_data);
	}

	if (main_ifr) {
		wbd_slave_add_hapd_options(main_ifr->ifname, cmd, &rem_len);
	} else {
		WBD_ERROR("Main Interface not found\n");
		ret = -1;
		goto end;
	}
	WBD_INFO("(Re)Starting hostapd. cmd[%s]\n", cmd);
	system(cmd);
end:
	WBD_EXIT();
	return ret;
}

/* Helper function to start hostapd for the given radio */
static void
wbd_slave_start_hostapd_per_radio(i5_dm_interface_type *i5_ifr)
{
	i5_dm_device_type *self_dev = NULL;
	i5_dm_bss_type *i5_bss = NULL;
	char cmd[WBD_MAX_BUF_512] = {0};
	char cmd1[WBD_MAX_BUF_256] = {0};
	int rem_len;
	WBD_ENTER();

	rem_len = sizeof(cmd);
	snprintf(cmd, rem_len, "hostapd");
	rem_len -= strlen(cmd);

	self_dev = i5DmGetSelfDevice();
	foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr->bss_list) {
		char filename[WBD_MAX_BUF_64] = {0};

		wbd_slave_create_virtual_interface(i5_ifr->ifname,
			i5_bss, self_dev->mld_nlinks);

		snprintf(filename, sizeof(filename), "/tmp/%s_hapd.conf", i5_bss->ifname);
		wbd_slave_create_hapd_config_file(filename, i5_bss);

		snprintf(cmd1, sizeof(cmd1), " /tmp/%s_hapd.conf ", i5_bss->ifname);
		if (rem_len > (strlen(cmd1) + 2)) {
			strncat(cmd, cmd1, rem_len);
			rem_len -= strlen(cmd1);
		}
		I5_BSS_SET_BSS_ADDED_TO_HAPD(i5_bss);
		break;
	}

	wbd_slave_add_hapd_options(i5_ifr->ifname, cmd, &rem_len);
	WBD_INFO("Starting hostapd for %s. cmd[%s]\n", i5_ifr->ifname, cmd);
	system(cmd);
	WBD_EXIT();
}

/* Function to start/restart hostapd, if required for MLO/Non-MLO cases */
static int
wbd_slave_check_start_restart_hostapd(int *is_added)
{
	i5_dm_device_type *self_dev = NULL;
	i5_dm_interface_type *iter_ifr = NULL;
	i5_dm_bss_type *i5_bss = NULL;
	int subunit;
	int mld_unit;
	bool single_hapd = FALSE;
	int ret = 0;
	WBD_ENTER();

	/* MLO with more than two MLD links uses single instance of hostapd */
	self_dev = i5DmGetSelfDevice();
	for (mld_unit = 0; mld_unit < WL_MAXBSSCFG; mld_unit++) {
		if (self_dev->mld_nlinks[mld_unit] >= 2) {
			single_hapd = TRUE;
			break;
		}
	}

	if (single_hapd) {
		WBD_INFO("MLO with atleast two MLD links present. Single Hostapd\n");
		foreach_i5glist_item(iter_ifr, i5_dm_interface_type, self_dev->interface_list) {
			if (!I5_IS_IFR_WIRELESS(iter_ifr->flags)) {
				continue;
			}

			/* Need to restart hostapd if an interface, with at least one bss, is not
			 * added initially.
			 */
			foreach_i5glist_item(i5_bss, i5_dm_bss_type, iter_ifr->bss_list) {
				subunit = wbd_slave_get_hostapd_interface_subunit(iter_ifr->ifname,
					NULL);
				if (subunit < 0) {
					WBD_INFO("Hostapd not running for %s. (re)start\n",
						iter_ifr->ifname);
					ret = wbd_slave_restart_hostapd();
					if (is_added) {
						*is_added = TRUE;
					}
				}
				break;
			}
		}
	} else {
		WBD_INFO("Need one hostapd per radio. Check if available \n");
		foreach_i5glist_item(iter_ifr, i5_dm_interface_type, self_dev->interface_list) {
			if (!I5_IS_IFR_WIRELESS(iter_ifr->flags)) {
				continue;
			}
			foreach_i5glist_item(i5_bss, i5_dm_bss_type, iter_ifr->bss_list) {
				subunit = wbd_slave_get_hostapd_interface_subunit(iter_ifr->ifname,
					NULL);
				if (subunit < 0) {
					WBD_INFO("Hostapd for %s in not running. start it\n",
						iter_ifr->ifname);
					wbd_slave_start_hostapd_per_radio(iter_ifr);
					if (is_added) {
						*is_added = TRUE;
					}
				}
				break;
			}
		}
	}
	WBD_EXIT();
	return ret;
}

/* Helper function to add new bss to hostpad */
static void
wbd_slave_add_new_bss_to_hostapd_for_bss(char *ifname, i5_dm_bss_type *i5_bss, char *ctrl_ifname,
	uint8 *mld_nlinks)
{
	char filename[WBD_MAX_BUF_64] = {0};
	char tmp[WBD_MAX_BUF_256] = {0};
	int ret = WBDE_OK;
	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(i5_bss, WBDE_INV_ARG);
	WBD_ASSERT_ARG(ifname, WBDE_INV_ARG);

	WBD_INFO("create_virtual_interface[%s] bss\n", i5_bss->ifname);
	wbd_slave_create_virtual_interface(ifname, i5_bss, mld_nlinks);
	/* Create the configuration file for each BSSes. Conf file should
	 * have only one BSS and its name should be specified using
	 * 'interface' keyword.
	 * 'bss' keyword should not be used because the hostapd will assume
	 * that it is a different BSS
	 */
	snprintf(filename, sizeof(filename), "/tmp/%s_hapd.conf", i5_bss->ifname);
	wbd_slave_create_hapd_config_file(filename, i5_bss);

	/* Now issue the hostapd_cli command to create the bss */
	snprintf(tmp, sizeof(tmp), "hostapd_cli -i %s add_bss %s", ctrl_ifname, filename);
	I5_BSS_SET_BSS_ADDED_TO_HAPD(i5_bss);
	system(tmp);
	WBD_INFO("Add BSS to hostap. Command[%s]\n", tmp);

end:
	WBD_EXIT();
}

/* Helper function to add new forced inactive main to hostpad */
static int
wbd_slave_add_new_forcedinactmain_to_hostapd(i5_dm_interface_type *i5_ifr,
	char *ctrl_ifname, uint8 *mld_nlinks)
{
	i5_frcd_inact_main_t *frcd_inact_main = NULL;
	int ret = WBDE_OK;

	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(i5_ifr, WBDE_INV_ARG);

	/* Traverse each forced inactive bss list */
	foreach_iglist_item(frcd_inact_main, i5_frcd_inact_main_t,
		i5_dm_network_topology.frcd_inact_main) {

		if (!frcd_inact_main->inact_bss) {
			continue;
		}

		if (I5_BSS_IS_BSS_ADDED_TO_HAPD(frcd_inact_main->inact_bss)) {
			WBD_INFO("BSS[%s] is already configured. skip it\n",
				frcd_inact_main->inact_bss->ifname);
			continue;
		}

		wbd_slave_add_new_bss_to_hostapd_for_bss(i5_ifr->ifname,
			frcd_inact_main->inact_bss, ctrl_ifname, mld_nlinks);

		ret = 1;
	}
end:
	WBD_EXIT();
	return ret;
}

/* Helper Fn to add new bss at run time to hostapd for the given interface */
int
wbd_slave_add_new_bss_to_hostapd_for_intf(i5_dm_interface_type *i5_ifr, uint8 *mld_nlinks,
	int *is_added)
{
	i5_dm_bss_type *i5_bss = NULL;
	int subunit;
	char ctrl_ifname[IFNAMSIZ+16] = {0};
	WBD_ENTER();

	/* Find the ctrl interface on which hostapd is running */
	subunit = wbd_slave_get_hostapd_interface_subunit(i5_ifr->ifname, NULL);
	if (subunit < 0) {
		/* If there are any BSS and still hostapd is not running then there is some issue
		 * Do not proceed further.
		 * If there are no BSS, then it may be the case where primary is bSTA and there is
		 * no virtual BSS(bcoz of tear down from controller)
		 */
		if (i5_ifr->BSSNumberOfEntries) {
			WBD_ERROR("Something wrong. Hostapd not running for %s\n",
				i5_ifr->ifname);
			return -1;
		}
		goto end;
	} else if (subunit == 0) {
		WBDSTRNCPY(ctrl_ifname, i5_ifr->ifname, sizeof(ctrl_ifname));
	} else {
		snprintf(ctrl_ifname, sizeof(ctrl_ifname), "%s.%d",
			i5_ifr->ifname, subunit);
	}

	foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr->bss_list) {
		if (I5_BSS_IS_BSS_ADDED_TO_HAPD(i5_bss)) {
			WBD_INFO("BSS[%s] is already configured. skip it\n",
				i5_bss->ifname);
			continue;
		}
		WBD_INFO("Add new bss to hostpad interface[%s] with bss_ifname[%s]\n",
			i5_ifr->ifname, i5_bss->ifname);
		wbd_slave_add_new_bss_to_hostapd_for_bss(i5_ifr->ifname, i5_bss, ctrl_ifname,
			mld_nlinks);
		if (is_added) {
			*is_added = 1;
		}
	}

	/* Add forced inactive main to hostpad only from Main */
	if (I5_IFR_IS_MAIN_LINK(i5_ifr)) {
		WBD_INFO("Add forced inactive main to hostpad[%s] from main\n", i5_ifr->ifname);
		if (wbd_slave_add_new_forcedinactmain_to_hostapd(i5_ifr, ctrl_ifname, mld_nlinks)) {
			if (is_added) {
				*is_added = 1;
			}
		}
	}

end:
	WBD_EXIT();
	return 0;
}

/* Check whether the CAC is running or not */
static bool
wbd_slave_is_dfs_cacstate_preism_cac(i5_dm_interface_type *i5_ifr)
{
	wl_dfs_status_all_t *dfs_status_all = NULL;
	wl_dfs_sub_status_t *sub = NULL;
	int count = 0, ret = WBDE_OK;
	bool cac_running = FALSE;
	WBD_ENTER();

	dfs_status_all = (wl_dfs_status_all_t *)wbd_malloc(WBD_MAX_BUF_128, &ret);
	if (!dfs_status_all) {
		goto end;
	}

	/* Check cac state for couple of times to avoid timing issue where wbd adds the bss to
	 * hostapd and later fw starts CAC.
	 */
	while (count++ <= 5) {
		blanket_get_dfs_status_all(i5_ifr->ifname, dfs_status_all, WBD_MAX_BUF_128);
		sub = &dfs_status_all->dfs_sub_status[0];
		if (sub->state == WL_DFS_CACSTATE_PREISM_CAC) {
			break;
		}
		usleep(WBD_GET_DFS_STATUS_GAP * 1000);
	}

	if (sub->state == WL_DFS_CACSTATE_PREISM_CAC) {
		WBD_INFO("[%s] Skip adding new BSS while CAC is running. "
			"Add it on CAC completion event\n", i5_ifr->ifname);
		cac_running = TRUE;
	}
	free(dfs_status_all);

end:
	WBD_INFO("%s: cac_running %d count %d\n", i5_ifr->ifname, cac_running, count);
	WBD_EXIT();
	return cac_running;
}

/* Function to add all new BSSes to network dynamically at run time */
static int
wbd_slave_add_new_bss_to_hostapd(int *is_added)
{
	i5_dm_device_type *i5_self_device = NULL;
	i5_dm_interface_type *i5_ifr = NULL, *i5_ifr_main = NULL;
	WBD_ENTER();

	i5_self_device = i5DmGetSelfDevice();

	/* First bringup all the BSS on MAIN interface */
	i5_ifr_main = i5DmFindMainMLOLinkInterface();
	if (i5_ifr_main) {
		/* Skip adding new BSS while CAC is running */
		if (!WBD_BAND_TYPE_LAN_5G(i5_ifr_main->band) ||
			!wbd_slave_is_dfs_cacstate_preism_cac(i5_ifr_main)) {

			if (wbd_slave_add_new_bss_to_hostapd_for_intf(i5_ifr_main,
				i5_self_device->mld_nlinks, is_added) < 0) {
				return -1;
			}
		}
	}

	foreach_i5glist_item(i5_ifr, i5_dm_interface_type, i5_self_device->interface_list) {
		if (!I5_IS_IFR_WIRELESS(i5_ifr->flags) || (i5_ifr == i5_ifr_main)) {
			continue;
		}

		/* Skip adding new BSS while CAC is running */
		if (WBD_BAND_TYPE_LAN_5G(i5_ifr->band) &&
			wbd_slave_is_dfs_cacstate_preism_cac(i5_ifr)) {
			continue;
		}

		if (wbd_slave_add_new_bss_to_hostapd_for_intf(i5_ifr,
			i5_self_device->mld_nlinks, is_added) < 0) {
			return -1;
		}
	}

	WBD_EXIT();
	return 0;
}

/* Update akm when fbt per BSS is enabled */
void
wbd_slave_update_akm_with_fbt_per_bss(i5_dm_bss_type *i5_bss)
{
	WBD_ENTER();
	if (!hapd_fbt_enabled(i5_bss->ifname)) {
		return;
	}
	wbd_slave_update_akm(i5_bss);
	wbd_slave_update_hapd_fbt_config(i5_bss->ifname, NULL);
	I5_BSS_SET_RELOAD_HAPD(i5_bss);

	WBD_EXIT();
}

/* Update akm when fbt is enabled */
void
wbd_slave_update_akm_with_fbt()
{
	i5_dm_device_type *i5_self_device = NULL;
	i5_dm_interface_type *i5_ifr = NULL;
	i5_dm_bss_type *i5_bss = NULL;
	WBD_ENTER();

	i5_self_device = i5DmGetSelfDevice();
	foreach_i5glist_item(i5_ifr, i5_dm_interface_type, i5_self_device->interface_list) {
		foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr->bss_list) {
			wbd_slave_update_akm_with_fbt_per_bss(i5_bss);
		}
	}

	wbd_slave_update_bss_config_to_hostapd();

	WBD_EXIT();
}

/* Issue Multi-AP iovar to firmware for the BSS */
static void
wbd_slave_apply_map_iovars_on_bss(i5_dm_bss_type *i5_bss)
{
	char prefix[IFNAMSIZ+18] = {0};
	int rrm_cap = 0;
	int rrm = 0;
	int ret = WBDE_OK;

	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(i5_bss, WBDE_INV_ARG);

	rrm_cap = (1 << DOT11_RRM_CAP_BCN_PASSIVE) | (1 << DOT11_RRM_CAP_BCN_ACTIVE) |
		(1 << DOT11_RRM_CAP_NEIGHBOR_REPORT);

	snprintf(prefix, sizeof(prefix), "%s_", i5_bss->ifname);

	WBD_INFO("%s: SET IOVAR map=0x%x\n", i5_bss->ifname, i5_bss->mapFlags);
	blanket_iovar_setint(i5_bss->ifname, "map", i5_bss->mapFlags);

	WBD_INFO("%s: SET IOVAR map_profile=0x%x\n", i5_bss->ifname, i5_config.map_profile);
	blanket_iovar_setint(i5_bss->ifname, "map_profile", i5_config.map_profile);

	/* Enable MBO by default */
	WBD_INFO("%s: SET IOVAR mbo ap_enable=1\n", i5_bss->ifname);
	blanket_set_mbo_ap_enable(i5_bss->ifname, 1);

	if (I5_IS_BSS_BACKHAUL(i5_bss->mapFlags)) {
		WBD_INFO("%s: SET IOVAR ucast_disassoc_on_bss_down=1\n",
			i5_bss->ifname);
		blanket_iovar_setint(i5_bss->ifname,
			"ucast_disassoc_on_bss_down", 1);
	}

	blanket_iovar_getint(i5_bss->ifname, "rrm", &rrm);
	if ((rrm & rrm_cap) != rrm_cap) {
		rrm |= rrm_cap;

		WBD_INFO("%s: SET IOVAR rrm=0x%x\n", i5_bss->ifname, rrm);
		blanket_iovar_setint(i5_bss->ifname, "rrm", rrm);
	}
end:
	WBD_EXIT();
}

/* Issue all Multi-AP iovar to firmware for all the BSS on a interface */
void
wbd_slave_apply_map_iovars_on_ifr(i5_dm_interface_type *i5_ifr)
{
	i5_dm_bss_type *i5_bss = NULL;
	i5_frcd_inact_main_t *frcd_inact_main = NULL;
	WBD_ENTER();

	foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr->bss_list) {

		/* Issue Multi-AP iovar to firmware for the BSS */
		wbd_slave_apply_map_iovars_on_bss(i5_bss);

	}

	/* Traverse each forced inactive bss list to apply map iovars */
	if (I5_IFR_IS_MAIN_LINK(i5_ifr)) {
		foreach_iglist_item(frcd_inact_main, i5_frcd_inact_main_t,
			i5_dm_network_topology.frcd_inact_main) {

			if (!frcd_inact_main->inact_bss) {
				continue;
			}
			WBD_INFO("iovar for forced inactive main[%s]\n",
				frcd_inact_main->inact_bss->ifname);
			wbd_slave_apply_map_iovars_on_bss(frcd_inact_main->inact_bss);
		}
	}
	WBD_EXIT();
}

/* Issue all Multi-AP iovar to firmware */
void
wbd_slave_apply_map_iovars(void)
{
	i5_dm_device_type *i5_self_device = NULL;
	i5_dm_interface_type *i5_ifr = NULL;
	WBD_ENTER();

	i5_self_device = i5DmGetSelfDevice();

	foreach_i5glist_item(i5_ifr, i5_dm_interface_type, i5_self_device->interface_list) {
		wbd_slave_apply_map_iovars_on_ifr(i5_ifr);
	}
	WBD_EXIT();
}

/* Apply FBT iovars */
void
wbd_slave_apply_fbt_iovars_per_bss(i5_dm_bss_type *i5_bss)
{
	int val = 0;
	char *strval = NULL;
	char prefix[IFNAMSIZ+18] = {0};
	unsigned char ea[ETHER_ADDR_LEN] = {0};
	WBD_ENTER();

	if (!hapd_fbt_enabled(i5_bss->ifname)) {
		return;
	}
	snprintf(prefix, sizeof(prefix), "%s_", i5_bss->ifname);

	WBD_INFO("%s: FBT enabled. SET IOVAR fbt=1\n", i5_bss->ifname);
	blanket_iovar_setint(i5_bss->ifname, "fbt", 1);

	val = blanket_get_config_val_int(prefix, NVRAM_FBT_OVERDS, 0);
	WBD_INFO("%s: SET IOVAR fbtoverds=%d\n", i5_bss->ifname, val);
	blanket_iovar_setint(i5_bss->ifname, "fbtoverds", val);

	val = blanket_get_config_val_int(prefix, NVRAM_FBT_MDID, 0);
	WBD_INFO("%s: SET IOVAR fbt_mdid=%d\n", i5_bss->ifname, val);
	blanket_iovar_setint(i5_bss->ifname, "fbt_mdid", val);

	strval = blanket_nvram_prefix_safe_get(prefix, NVRAM_FBT_R0KH_ID);
	val = strlen(strval);
	if (val) {
		WBD_INFO("%s: SET IOVAR fbt_r0kh_id=%s len=%d\n",
			i5_bss->ifname, strval, val);
		blanket_iovar_set(i5_bss->ifname, "fbt_r0kh_id",
			strval, val);
	}

	strval = blanket_nvram_prefix_safe_get(prefix, NVRAM_FBT_R1KH_ID);
	ether_atoe(strval, ea);
	WBD_INFO("%s: SET IOVAR fbt_r1kh_id=["MACF"]\n",
		i5_bss->ifname, ETHERP_TO_MACF(ea));
	blanket_iovar_set(i5_bss->ifname, "fbt_r1kh_id", ea, sizeof(ea));

	val = blanket_get_config_val_int(prefix, NVRAM_FBT_REASSOC_TIME, 0);
	WBD_INFO("%s: SET IOVAR fbt_reassoc_time=%d\n", i5_bss->ifname, val);
	blanket_iovar_setint(i5_bss->ifname, "fbt_reassoc_time", val);

	val = blanket_get_config_val_int(prefix, NVRAM_FBT_AP, 0);
	WBD_INFO("%s: SET IOVAR fbt_ap=%d\n", i5_bss->ifname, val);
	blanket_iovar_setint(i5_bss->ifname, "fbt_ap", val);

	WBD_EXIT();
}

/* Apply FBT iovars */
void
wbd_slave_apply_fbt_iovars()
{
	i5_dm_device_type *i5_self_device = NULL;
	i5_dm_interface_type *i5_ifr = NULL;
	i5_dm_bss_type *i5_bss = NULL;
	WBD_ENTER();

	i5_self_device = i5DmGetSelfDevice();

	foreach_i5glist_item(i5_ifr, i5_dm_interface_type, i5_self_device->interface_list) {
		foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr->bss_list) {
			wbd_slave_apply_fbt_iovars_per_bss(i5_bss);
		}
	}
	WBD_EXIT();
}

/* Function to start ACSD */
static void
wbd_slave_check_start_acsd()
{
	i5_dm_device_type *self_dev = NULL;
	i5_dm_interface_type *iter_ifr = NULL;
	i5_dm_bss_type *i5_bss = NULL;
	int acsd_process_count = 0;
	bool start_acsd = FALSE;
	char cmd[WBD_MAX_BUF_64] = {0};
	WBD_ENTER();

	self_dev = i5DmGetSelfDevice();

	foreach_i5glist_item(iter_ifr, i5_dm_interface_type, self_dev->interface_list) {
		if (!I5_IS_IFR_WIRELESS(iter_ifr->flags)) {
			continue;
		}

		/* Need to start ACSD if atleast one BSS exists in any of the interface */
		foreach_i5glist_item(i5_bss, i5_dm_bss_type, iter_ifr->bss_list) {
			/* If the interface name is already present in acs_ifnames, then acsd would
			 * have already started
			 */
			if (wbd_slave_add_ifname_to_list(iter_ifr->ifname, NVRAM_ACS_IFNAMES)
				== 0) {
				WBD_INFO("%s: Need to start acsd\n", iter_ifr->ifname);
				start_acsd = TRUE;
			}
			break;
		}
	}

	if (start_acsd) {
		/* acsd2 process duplicate checking */
		if ((acsd_process_count = proc_get_instance_count("acsd2")) > 0) {
			WBD_WARNING("acsd2 process count=%d, already exist ...\n",
				acsd_process_count);
			goto end;
		}

		snprintf(cmd, sizeof(cmd), "acsd2 &");
		WBD_INFO("%s\n", cmd);
		system(cmd);
	}

end:
	WBD_EXIT();
}

/* Currently two supplicant instances one with MLD(for TWO STAs) and one more supplicant without
 * MLD(For just one STA) is not supported. So, if there is such combination, convert the single STA
 * which is not part of MLD to AP.
 * The idea is to convert all the bSTA interfaces which are not part of bSTA MLD configuration
 * to AP if there are more than one other bSTAs are part of MLD.
 */
static void
wbd_slave_convert_to_ap_based_on_bsta_mld_conf(ieee1905_policy_config *policy)
{
	int is_mlo_enabled;
	i5_dm_device_type *i5_device = i5DmGetSelfDevice();
	i5_dm_interface_type *i5_ifr;
	unsigned char max_bsta_links;
	WBD_ENTER();

	if (!policy || !policy->bsta_mld_conf) {
		WBD_INFO("No bSTA MLD configuration\n");
		goto end;
	}

	/* STA to AP convertion is required only if 2 STA interfaces are part of an MLD and other
	 * is not part of an MLD. So, if only one is part of MLD, then all the STA will act as
	 * pseudo MLO. In this case no need to convert STA to AP.
	 */
	max_bsta_links =
		(i5_device->WiFi7AgentCaps.MaxLinks & IEEE1905_WiFi7_BSTA_MAX_LINKS_MASK) + 1;
	if ((policy->bsta_mld_conf->affliated_bstas.count <= 1) ||
		(policy->bsta_mld_conf->affliated_bstas.count == max_bsta_links)) {
		WBD_INFO("Number of RUID's in bSTA MLD configuration is %d and max_bsta_links %d. "
			"So, skip converting AP to STA\n",
			policy->bsta_mld_conf->affliated_bstas.count, max_bsta_links);
		goto end;
	}

	/* Go through each bSTA */
	foreach_i5glist_item(i5_ifr, i5_dm_interface_type, i5_device->interface_list) {

		if (!I5_IS_BSS_STA(i5_ifr->mapFlags)) {
			continue;
		}

		is_mlo_enabled = i5DmFindRUIDInbSTAMLDConf(policy->bsta_mld_conf,
			i5_ifr->InterfaceId) ? 1 : 0;
		WBD_INFO("%s: "MACF" is_mlo_enabled %d\n", i5_ifr->ifname,
			I5_MAC_PRM(i5_ifr->InterfaceId), is_mlo_enabled);

		/* If RUID is not present in bSTA MLD configuration means needs to convert STA to
		 * AP and remove ifname from map_bsta_ifnames and mld0_ifnames
		 */
		if (!is_mlo_enabled) {
			i5_ifr->mapFlags &= ~IEEE1905_MAP_FLAG_STA;
			blanket_nvram_prefix_unset(i5_ifr->prefix, NVRAM_MAP);
			blanket_nvram_prefix_set(i5_ifr->prefix, NVRAM_MODE, "ap");
			wbd_slave_remove_ifname_from_list(i5_ifr->ifname, NVRAM_MAP_BHSTA_IFNAMES);
			wbd_slave_remove_ifname_from_mldxifnames(i5_ifr->ifname);
			WBD_INFO("ifname[%s] prefix[%s] unset %s%s and set %s%s to ap\n",
				i5_ifr->ifname, i5_ifr->prefix, i5_ifr->prefix, NVRAM_MAP,
				i5_ifr->prefix, NVRAM_MODE);
			((i5_config_type*)ieee1905_get_i5_config())->flags |=
				I5_CONFIG_FLAG_RESTART_REQUIRED;
			nvram_commit();
		}
	}

end:
	WBD_EXIT();
}

/* Apply backhaul STA MLD configuration. Basically adding or removing ifname from mldx_ifnames
 * NVRAM based on whether the MLO should be enabled or not
 */
static int
wbd_slave_apply_bsta_mld_config(i5_dm_interface_type *i5_ifr, ieee1905_policy_config *policy,
	wbd_mld_reconfig_op_type_t *out_op)
{
	int ret = 0, is_mlo_enabled = 0, no_match;
	i5_dm_interface_type *i5_ifr_main;
	WBD_ENTER();

	WBD_ASSERT_ARG(policy, WBDE_INV_ARG);

	if (policy->bsta_mld_conf) {
		WBD_INFO("ifname[%s] affiliated bsta count %d\n", i5_ifr->ifname,
			policy->bsta_mld_conf->affliated_bstas.count);
		// If bSTA MLD is present, check whether ifname is present in mldx_fnames or not.
		is_mlo_enabled = i5DmFindRUIDInbSTAMLDConf(policy->bsta_mld_conf,
			i5_ifr->InterfaceId) ? 1 : 0;
	} else {
		WBD_INFO("ifname[%s] no bSTA MLD configuration\n", i5_ifr->ifname);
		is_mlo_enabled = FALSE;
	}

	/* If bSTA MLD config request does not have current interface in affliated list,
	* remove it so that bSTA MLD response TLV will not include it and vice versa.
	*/
	if (!is_mlo_enabled) {
		WBD_INFO("Deleting bSTA MLD link"MACF"\n", ETHERP_TO_MACF(i5_ifr->InterfaceId));
		i5DeleteBackhaulSTAMLDConf(i5_ifr->InterfaceId);
		if (out_op) {
			*out_op = DEL_LINK;
		}
	} else {
		WBD_INFO("Adding bSTA MLD link"MACF"\n", ETHERP_TO_MACF(i5_ifr->InterfaceId));
		i5AddBackhaulSTAMLDConf(i5_ifr->InterfaceId, i5_ifr->self_mld_addr, NULL);
		if (out_op) {
			*out_op = ADD_LINK;
		}
	}

	// Enable mlo only if there are at least 2 link to form a mld.
	if (is_mlo_enabled && policy->bsta_mld_conf &&
		policy->bsta_mld_conf->affliated_bstas.count <= 1) {
		is_mlo_enabled = FALSE;
	}

	/* Without MLO enabled in main link, STA cannot form a MLD. Disable the MLO */
	if (!I5_IFR_IS_MAIN_LINK(i5_ifr) && is_mlo_enabled) {
		i5_ifr_main = i5DmFindMainMLOLinkInterface();
		if (i5_ifr_main) {
			if (blanket_nvram_prefix_match_mld_ifnames(0, i5_ifr_main->ifname, TRUE)) {
				is_mlo_enabled = FALSE;
				WBD_INFO("In Main Link %s MLO is not enabled. Without MLO enabled "
					"in main link, STA cannot form a MLD. Disable the MLO "
					"in Aux %s\n", i5_ifr_main->ifname, i5_ifr->ifname);
			}
		}
	}

	no_match = blanket_nvram_prefix_match_mld_ifnames(0, i5_ifr->ifname, is_mlo_enabled);

	/* If the mldx_ifnames is not matching based on MLO enabled or not.
	 * if MLO is enabled, then ifname should be present in mldx_ifnames
	 * if MLO is disabled, then ifname should not be present in mldx_ifnames
	 */
	if (no_match) {
		/* If MLO enabled, then add ifname to mldx_ifnames 0 else remove from it */
		if (is_mlo_enabled) {
			wbd_slave_add_ifname_to_mldxifnames(i5_ifr->ifname, i5_ifr->prefix, 0);
		} else {
			wbd_slave_remove_ifname_from_mldxifnames(i5_ifr->ifname);
		}

		/* Remove BSSID NVRAMs from all the backhaul STA interfaces. This is required bcoz
		 * other wise when we move from non MLO to MLO the supplicant might join on
		 * single link that too on AUX. This can happen when we move from MLO to non MLO too
		 */
		 wbd_slave_unset_all_bsta_interfaces_bssid(NULL);
		goto end;
	}

	ret = -1;

end:
	WBD_EXIT();
	return ret;
}

/* Check whether the backhaul STA MLD configuration is valid or not */
static bool
wbd_slave_is_bsta_mld_config_valid()
{
	bool ret = TRUE;
	i5_dm_device_type *i5_self_dev = NULL;
	i5_dm_interface_type *i5_ifr;
	uint8 non_mlo_cnt = 0, mlo_cnt = 0;
	char *mld_ifnames = blanket_nvram_safe_get(NVRAM_BSTA_MLD_IFNAMES);
	WBD_ENTER();

	i5_self_dev = i5DmGetSelfDevice();
	/* Loop through backhaul STA interfaces in this device and count the number of affiliated
	 * bSTAs and pseudo MLO bSTAs
	 */
	foreach_i5glist_item(i5_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {
		if (!I5_IS_BSS_STA(i5_ifr->mapFlags)) {
			continue;
		}

		if (find_in_list(mld_ifnames, i5_ifr->ifname)) {
			mlo_cnt++;
		} else {
			non_mlo_cnt++;
		}
	}

	/* In a device there cannot be a MLD and pseudo MLO STAs */
	if ((mlo_cnt > 1) && non_mlo_cnt) {
		WBD_ERROR("In a device there cannot be a MLD and pseudo MLO bSTAs. MLO Count %u "
			"Non MLO Count %u\n", mlo_cnt, non_mlo_cnt);
		ret = FALSE;
	}

	WBD_EXIT();
	return ret;
}

/* Get MLD unit for a given SSID if the interface is AUX */
static void
wbd_slave_get_mld_unit_for_new_aux_bss(i5_dm_interface_type *i5_ifr, ieee1905_ssid_type *ssid,
	int8 *mld_unit)
{
	wbd_slave_ssid_mldunit_map_t *ssid_mldunit;

	if (!I5_IS_IFR_MLO_ENAB(i5_ifr->flags)) {
		*mld_unit = -1;
		WBD_DEBUG("For SSID %s mld_unit is %d\n", (char*)ssid->SSID, *mld_unit);
		return;
	}
	if (!I5_IFR_IS_MAIN_LINK(i5_ifr)) {
		ssid_mldunit = wbd_slave_find_ssid_in_ssid_mldunit_map(ssid);
		*mld_unit = ssid_mldunit ? ssid_mldunit->mld_unit : -1;
		WBD_DEBUG("For SSID %s mld_unit is %d\n", (char*)ssid->SSID, *mld_unit);
	}
}

/* In case primary interface is managed outside the smartmesh than increment mld unit to be
 * used for smartmesh. This covers both the cases where all three radios are operating in psudo
 * mlo mode or subset of them are operating as a mld with mld0_ifnames nvram being predefined.
 */
static int
wbd_slave_check_and_update_mld_unit_for_mld0(char *ifname, int8 *mld_unit)
{
	char *non_map_ifnames;
	int unit, subunit;

	if (!mld_unit) {
		return WBDE_INV_ARG;
	}

	*mld_unit = DEF_MAP_MLO_MLD_UNIT;

	if (get_ifname_unit(ifname, &unit, &subunit) < 0) {
		return WBDE_INV_ARG;
	}

	if (subunit != -1) {
		return WBDE_INV_ARG;
	}

	non_map_ifnames = blanket_nvram_safe_get(NVRAM_NON_MAP_IFNAMES);

	if (find_in_list(non_map_ifnames, ifname)) {
		*mld_unit = DEF_MAP_MLO_MLD_UNIT + 1;
	}

	WBD_INFO("ifname[%s] non_map_ifnames[%s] smartmesh will use mld_unit after %d \n",
		ifname, non_map_ifnames, *mld_unit);

	return WBDE_OK;
}

/* Update the encrypt type for a BSS info */
static void
wbd_slave_update_encrypt_type_for_bss(ieee1905_client_bssinfo_type *bss_info, int is_gcmp_cap)
{
	uint gcmp_enable = 0;

	/* In case of security IE, the security IE can hold all the excryption types. So, no need
	 * to add gcmp256
	 */
	if (bss_info->AuthType & IEEE1905_AUTH_INVALID) {
		return;
	}

	/* If AuthType has SAE_EXT or supports gcmp,
	 *  add gcmp256 to crypto
	 */
	gcmp_enable = blanket_get_config_val_uint(NULL, NVRAM_MAP_GCMP256, 1);

	if (is_gcmp_cap == TRUE) {
		if (bss_info->AuthType == IEEE1905_AUTH_SAE_EXT) {
			/* SAE_EXT only -> GCMP256 only */
			bss_info->EncryptType = IEEE1905_ENCR_GCMP256;
		} else if ((gcmp_enable && (bss_info->AuthType & IEEE1905_AUTH_SAE)) ||
			(bss_info->AuthType & IEEE1905_AUTH_SAE_EXT)) {
			bss_info->EncryptType |= IEEE1905_ENCR_GCMP256;
		} else {
			bss_info->EncryptType &= ~IEEE1905_ENCR_GCMP256;
		}
	} else {
		bss_info->EncryptType &= ~IEEE1905_ENCR_GCMP256;
	}
}

/* Update the encrypt type for backhaul STA info and for all the BSS info's received from the
 * controller
 */
static void
wbd_slave_update_encrypt_type_of_all_bss_infos(ieee1905_glist_t *bssinfo_list, int is_gcmp_cap)
{
	ieee1905_client_bssinfo_type *bsta_info, *iter_bss;

	bsta_info = ((i5_config_type*)ieee1905_get_i5_config())->bsta_info;
	/* bsta_info will be NULL in case of DPP onboarding or in case the controller is old */
	if (bsta_info) {
		wbd_slave_update_encrypt_type_for_bss(bsta_info, is_gcmp_cap);
	}

	foreach_iglist_item(iter_bss, ieee1905_client_bssinfo_type, *bssinfo_list) {
		wbd_slave_update_encrypt_type_for_bss(iter_bss, is_gcmp_cap);
	}
}

/* Find the next available BSS index on an interface.
 * Priority order:
 * 1. Check indices 0 to nxt_free_bss_idx for disabled BSS (bss_enabled=0) with matching SSID
 *    - reuse it to retain the index
 * 2. If not found, use nxt_free_bss_idx as the next free slot
 *
 * Returns:
 *   >= 0: BSS index found
 *   -1: No BSS index available
 */
static int
wbd_find_next_bss_index_in_main_for_aux_mld(i5_dm_interface_type *i5_ifr, ieee1905_ssid_type *ssid,
	uint8 *nxt_free_bss_idx)
{
	uint8 idx = *nxt_free_bss_idx, i;
	char ifname[IFNAMSIZ + 4], prefix[IFNAMSIZ * 2];
	char *non_map_ifnames = NULL;
	char *nvval;
	bool found = FALSE;

	WBD_ENTER();

	non_map_ifnames = blanket_nvram_safe_get(NVRAM_NON_MAP_IFNAMES);
	WBD_DEBUG("Finding next BSS index on %s. Current free index: %u\n",
		i5_ifr->ifname, *nxt_free_bss_idx);

	/* Find a BSS in interface. Priority order:
	 * 1. First, check indices 0 to nxt_free_bss_idx for disabled BSS (bss_enabled=0)
	 *    with matching SSID - reuse it to retain the index
	 * 2. If not found, search from nxt_free_bss_idx onwards for a free slot
	 */
	for (i = 0; i < WL_MAXBSSCFG; i++) {
		if (i == 0) {
			snprintf(ifname, sizeof(ifname), "%s", i5_ifr->ifname);
		} else {
			snprintf(ifname, sizeof(ifname), "%s.%u", i5_ifr->ifname, i);
		}
		snprintf(prefix, sizeof(prefix), "%s_", ifname);

		/* Skip if forced_inactive is already set by some other MLD */
		if (blanket_get_config_val_int(prefix, NVRAM_FORCED_INACTIVE, 0) == 1) {
			WBD_DEBUG("%s: %s%s is already set, skip\n", ifname, prefix,
				NVRAM_FORCED_INACTIVE);
			continue;
		}

		/* Skip if this BSS is part of non map ifnames */
		if (find_in_list(non_map_ifnames, ifname)) {
			WBD_DEBUG("%s: is found in %s(%s), skip\n", ifname, NVRAM_NON_MAP_IFNAMES,
				non_map_ifnames);
			continue;
		}

		/* Priority 1: For indices below nxt_free_bss_idx, check if this is a disabled
		 * BSS with matching SSID that we can reuse
		 */
		if (i < idx && ssid) {
			/* Check if bss_enabled is 0 (disabled BSS) */
			if (blanket_get_config_val_int(prefix, NVRAM_BSS_ENABLED, 0) == 0) {
				/* Check if SSID matches */
				nvval = blanket_nvram_prefix_safe_get(prefix, NVRAM_SSID);
				if (ssid->SSID_len == strlen(nvval) &&
					memcmp(ssid->SSID, nvval, ssid->SSID_len) == 0) {
					WBD_INFO("Found disabled BSS[%s] with matching SSID[%s]. "
						"Reusing index %d\n", ifname, nvval, i);
					idx = i;
					found = TRUE;
					break;
				}
			}
			/* Not a match, continue searching */
			continue;
		}

		/* Priority 2: For indices >= nxt_free_bss_idx, any available slot is acceptable */
		WBD_INFO("Using %s as free BSS index %d\n", ifname, i);
		idx = i;
		found = TRUE;
		break;
	}

	if (!found) {
		WBD_WARNING("No available BSS index found on interface %s\n", i5_ifr->ifname);
		WBD_EXIT();
		return -1;
	}

	WBD_INFO("Found BSS index %d on %s\n", idx, i5_ifr->ifname);
	WBD_EXIT();
	return idx;
}

/* For forming a MLD, BSS in main is required. So, for that we need to create a dummy BSS in
 * main and set a NVRAM named forced_inactive where it will not beacon
 */
static int
wbd_slave_create_dummy_bss_in_main_for_aux_mld(i5_dm_interface_type *i5_ifr_main,
	ieee1905_client_bssinfo_type *bss, uint8 *nxt_free_bss_idx, int8 *mld_unit,
	char *ifnames_list)
{
	int ret = -1, unit, subunit, idx;
	char ifname[IFNAMSIZ + 4], nvname[NVRAM_MAX_PARAM_LEN], prefix[IFNAMSIZ * 2];
	char strmld_unit[WBD_MAX_BUF_16];
	char strmap[WBD_MAX_BUF_16];
	i5_frcd_inact_main_t *frcd_inact_main = NULL;
	i5_dm_device_type *i5_dev = NULL;
	unsigned char bss_mac[ETHER_ADDR_LEN];
	char *nvval;
	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_dev, &ret);

	/* Find the next available BSS index, preferring disabled BSS with matching SSID */
	idx = wbd_find_next_bss_index_in_main_for_aux_mld(i5_ifr_main, &bss->ssid,
		nxt_free_bss_idx);

	/* If no BSS index found, forming MLD is not possible for the AUX BSS without MAIN */
	if (idx < 0) {
		WBD_ERROR("Failed to find available BSS index on interface %s\n",
			i5_ifr_main->ifname);
		goto end;
	}
	if (idx == 0) {
		snprintf(ifname, sizeof(ifname), "%s", i5_ifr_main->ifname);
	} else {
		snprintf(ifname, sizeof(ifname), "%s.%u", i5_ifr_main->ifname, idx);
	}

	WBD_INFO("Got %s (index %d) as free BSS index on main\n", ifname, idx);
	snprintf(prefix, sizeof(prefix), "%s_", ifname);

	/* This index is used. So, update the free BSS index */
	*nxt_free_bss_idx = (idx + 1);

	/* MLD unit for this AUX BSS will be BSS index of MAIN */
	*mld_unit = idx;

	/* Create a virtual dummy BSS */
	if (get_ifname_unit(ifname, &unit, &subunit) < 0) {
		WBD_ERROR("Failed to get unit and subunit from ifname %s\n", ifname);
		goto end;
	}
	if (idx != 0) {
		/* Erase the Free BSS and create dummy virtual interface */
		wbd_slave_erase_bss(ifname, idx, FALSE);
		wbd_create_vif(unit, subunit);
	}

	/* Update the local ifnames list */
	add_to_list(ifname, ifnames_list,
		ieee1905_calc_lanifnames_list_bufsize());
	WBD_INFO("%s is added to ifnames_list (%s)\n",
		ifname, ifnames_list);

	/* Add this dummy BSS to mldx_ifnames and set wlx.y_mld_unit */
	snprintf(nvname, sizeof(nvname), "mld%d_ifnames", (*mld_unit));
	WBD_INFO("MLO should be enabled. Add %s to %s as dummy BSS\n",
		ifname, nvname);
	wbd_slave_add_ifname_to_list(ifname, nvname);
	snprintf(strmld_unit, sizeof(strmld_unit), "%d", (*mld_unit));
	blanket_nvram_prefix_set(prefix, NVRAM_MLD_UNIT, strmld_unit);
	blanket_nvram_prefix_unset(prefix, NVRAM_BSS_MLO_MODE);
	blanket_nvram_prefix_unset(prefix, NVRAM_EHT_BSSEHTMODE);

	wbd_slave_apply_basic_ap_nvrams(prefix, bss);

	/* Set forced_inactive NVRAM so that it should not beacon */
	blanket_nvram_prefix_set(prefix, NVRAM_FORCED_INACTIVE, "1");

	/* Add dummy bss with backhaul map flag */
	if (I5_IS_BSS_BACKHAUL(bss->map_flag)) {
		snprintf(strmap, sizeof(strmap), "%d", bss->map_flag);
		blanket_nvram_prefix_set(prefix, NVRAM_MAP, strmap);
		WBD_INFO("Forced inactive set on the Interface[%s],setting backhaul map flag\n",
			ifname);
	}

	/* add SSID and MLD unit to the SSID MLD unit mapping table */
	wbd_slave_add_ssid_in_ssid_mldunit_map(&bss->ssid, (*mld_unit));

	frcd_inact_main =  i5DmAddForcedInactiveMain(ifname, (*mld_unit));

	if (!frcd_inact_main) {
		WBD_ERROR("Failed to create forced inactive main[%s] in main interface[%s]\n",
			ifname, i5_ifr_main->ifname);
		goto end;
	}

	i5_dev->mld_nlinks[*mld_unit]++;

	nvval = blanket_nvram_prefix_safe_get(prefix, NVRAM_HWADDR);
	if ((nvval[0] == '\0') || (i5String2MacAddr(nvval, bss_mac) == NULL)) {
		WBD_ERROR("Bss[%s] prefix[%s] failed to convert hwaddr[%s] to mac addr\n",
			ifname, prefix, nvval);
		goto end;
	}

	WBD_INFO("Create a dummy i5BSS for forced inactive main [%s] mld_unit[%d] "
		"mld_nlinks[%d]\n", ifname, *mld_unit, i5_dev->mld_nlinks[*mld_unit]);
	frcd_inact_main->inact_bss = i5DmForcedInactiveMainDummyBSSNew(bss_mac, ifname,
		bss->ssid.SSID, bss->ssid.SSID_len, bss->map_flag, *mld_unit);
	if (!frcd_inact_main->inact_bss) {
		WBD_ERROR("Failed to create dummy bss[%s] in the forced inactive main\n",
			ifname);
		goto end;
	}

	WBDSTRNCPY(frcd_inact_main->inact_bss->prefix, prefix,
		sizeof(frcd_inact_main->inact_bss->prefix));
	ret = 0;

end:
	WBD_EXIT();
	return ret;
}

/* Start wps_pbcd */
void
wbd_slave_restart_wps_pbcd_cb(bcm_usched_handle *hdl, void *arg)
{
	const char *cmd = "killall -12 eapd";
	wbd_info_t *info = wbd_get_ginfo();

#ifndef RDKB
	system("wps_pbcd");
#else
	/* RDKB uses SIGUSER1 to reinit wps_pcbd */
	system("killall -SIGUSR1 wps_pbcd &");
#endif /* RDKB */

	/* Check flag to ensure new bss created on the secondary bridge interface,
	 * flag set send reload command to EAPD to include guest network also part
	 * of EAPD to receive the events in cases without restart
	 */
	if (info->wbd_slave->flags & WBD_BKT_SLV_FLAGS_EAPD_RELOAD) {
		WBD_INFO("EAPD reload to recieve guest network events \n");
		WBD_INFO("%s", cmd);
		system(cmd);

		info->wbd_slave->flags &= ~WBD_BKT_SLV_FLAGS_EAPD_RELOAD;
	}
}

/* kill wps_pbcd and start a timer to restart it */
int
wbd_slave_create_wps_pbcd_restart_timer(wbd_info_t *info)
{
	int ret = WBDE_OK;

	ret = wbd_add_timers(info->hdl, info,
		WBD_SEC_MICROSEC(info->max.tm_rc_restart),
		wbd_slave_restart_wps_pbcd_cb, 0);

	if (ret == WBDE_OK) {
#ifndef RDKB
		system("killall wps_pbcd");
#else
		WBD_INFO("RDKB scheduling wps_pbcd reinit\n");
#endif /* RDKB */
	}
	return 0;
}

void
wbd_slave_open_hapd_control_port(wbd_info_t *info)
{
	i5_dm_device_type *self_dev = NULL;
	i5_dm_interface_type *iter_ifr = NULL;
	i5_dm_bss_type *i5_bss = NULL;
	int ret = WBDE_OK;

	self_dev = i5DmGetSelfDevice();
	foreach_i5glist_item(iter_ifr, i5_dm_interface_type, self_dev->interface_list) {
		if (!I5_IS_IFR_WIRELESS(iter_ifr->flags)) {
			continue;
		}
		foreach_i5glist_item(i5_bss, i5_dm_bss_type, iter_ifr->bss_list) {
			wbd_hapd_ctrl_t *hapd_ctrl = NULL;
			if (!i5_bss->hapd_hdl) {
				/* Initialize wpa ctrl data to open connection to control port */
				hapd_ctrl = (wbd_hapd_ctrl_t *)wbd_malloc(sizeof(*hapd_ctrl),
					&ret);
				if (!hapd_ctrl) {
					WBD_ERROR("Failed to allocate memory for hadp_ctrl\n");
					continue;
				}

				/* Allocate memory for rsn report */
				i5_bss->rsn_report =
					wbd_malloc(sizeof(rsn_diagnostic_report_type), &ret);
				if (!i5_bss->rsn_report) {
					WBD_ERROR("Failed to allocate memory for "
						"rsn report\n");
					free(hapd_ctrl);
					continue;
				}

				snprintf(hapd_ctrl->wpa_ctrl_dir, sizeof(hapd_ctrl->wpa_ctrl_dir),
					"%s/hostapd/%s", WBD_HAPD_SUPP_CTRL_DIR, i5_bss->ifname);
				i5_bss->hapd_hdl = (void *)hapd_ctrl;
				hapd_ctrl->self_bss = i5_bss;
			} else {
				hapd_ctrl = (wbd_hapd_ctrl_t *)i5_bss->hapd_hdl;
				/* Skip if control port is already opened */
				if (hapd_ctrl->wpa_ctrl_handle) {
					continue;
				}
			}
			wbd_create_wpa_hapd_control_handle(info,
				(wbd_hapd_ctrl_t *)i5_bss->hapd_hdl,
				wbd_process_hapd_ctrl_evt_fd_cb);
		}
	}
}

/* This creates the BSS on the interface */
int wbd_slave_create_bss_on_ifr(wbd_info_t *info, char *ifname,
	ieee1905_glist_t *bssinfo_list, ieee1905_policy_config *policy, unsigned char policy_type)
{
	ieee1905_client_bssinfo_type *prim_bss, *iter_bss, *bh_iter_bss, *next_bss = NULL;
	char prefix[IFNAMSIZ] = {0}, tmpvif[IFNAMSIZ+16], vif_prefix[IFNAMSIZ+18] = {0};
	char tmp[NVRAM_MAX_VALUE_LEN];
	char *bh_sta_list;
	int idx = 0, unit, ret = -1, list_change;
	bool backhaul_bss_found = FALSE, is_primary_sta = FALSE, is_primary_non_map_bss = FALSE;
	i5_dm_interface_type *i5_ifr = NULL, *i5_ifr_main = NULL;
	i5_dm_device_type *i5_dev = NULL;
	wbd_ifr_item_t *ifr_vndr_data;
	char *ifnames_list = NULL, *non_map_ifnames = NULL;
	int count_bssinfo_enabled = 0, is_gcmp_cap;
	i5_dm_network_topology_type *i5_topology = ieee1905_get_datamodel();
	int8 mld_unit = -1;
	int bss_count;
	ieee1905_client_bssinfo_type *bsta_info;  /* bSTA credentials received from controller */

	WBD_ENTER();

	if (!bssinfo_list) {
		goto end;
	}

	/* Find the self interface from ifname */
	if ((i5_ifr = wbd_ds_get_self_i5_ifr_from_ifname(ifname, NULL)) == NULL) {
		WBD_WARNING("Self Interface not found for ifname[%s]\n", ifname);
		goto end;
	}

	i5_ifr_main = i5DmFindMainMLOLinkInterface();

	/* This function gets called for MAIN interface first and function
	 * wbd_slave_convert_to_ap_based_on_bsta_mld_conf is need to be called only once
	 */
	if (i5_ifr_main == i5_ifr) {
		/* Need to convert STA to AP if a particular interface is not part of bSTA MLD conf.
		 * This has to be done in the beginning, before reading STA NVRAM, bcoz it converts
		 * STA to AP
		 */
		wbd_slave_convert_to_ap_based_on_bsta_mld_conf(policy);
	}

	/* Get Prefix from OS specific interface name */
	blanket_get_interface_prefix(ifname, prefix, sizeof(prefix));

	/* Get Unit of Primary Interface */
	unit = blanket_get_config_val_int(prefix, NVRAM_UNIT, 0);

	/* Get First BSS Info in BSS Info List */
	prim_bss = (ieee1905_client_bssinfo_type *)dll_head_p(&(bssinfo_list->head));

	/* Get GCMP capability of interface */
	is_gcmp_cap = wl_wlif_get_chip_cap(ifname, "gcmp");

	/* read the non MAP ifnames to be retained as it is. This has the list of ifnames to be
	 * managed outside of smartmesh
	 */
	non_map_ifnames = blanket_nvram_safe_get(NVRAM_NON_MAP_IFNAMES);
	is_primary_non_map_bss = find_in_list(non_map_ifnames, ifname) ? 1 : 0;
	is_primary_sta = (nvram_match(strcat_r_s(prefix, NVRAM_MODE, tmp, sizeof(tmp)), "sta") ||
		nvram_match(strcat_r_s(prefix, NVRAM_MODE, tmp, sizeof(tmp)), "wet")) ? 1 : 0;

	bsta_info = ((i5_config_type*)ieee1905_get_i5_config())->bsta_info;
	WBD_DEBUG("ifname[%s] GCMP CAP[%d] is_primary_sta[%d] bsta_info[%s]\n",
		ifname, is_gcmp_cap, is_primary_sta,
		(bsta_info ? "Present" : "Not Present"));

	/* Update the encrypt type for backhaul STA info and for all the BSS info's received from
	 * the controller
	 */
	wbd_slave_update_encrypt_type_of_all_bss_infos(bssinfo_list, is_gcmp_cap);

	/* If the primary is bSTA and bSTA credentials received from controller in M8, then apply
	 * the credentials if there is any change
	 */
	if (is_primary_sta && bsta_info && !is_primary_non_map_bss) {
		/* Check if the credentials matching with the credentials which are already set */
		if (wbd_slave_same_bss_common_setting(ifname, prefix, bsta_info, i5_ifr) == 0) {
			wlif_bss_t bss_in;

			bzero(&bss_in, sizeof(bss_in));
			if ((osifname_to_nvifname(ifname, bss_in.nvifname,
				sizeof(bss_in.nvifname))) != 0) {
				WBD_ERROR("Ifname[%s] failed to convert osifname to nvifname\n",
					ifname);
			}
			WBDSTRNCPY(bss_in.ifname, ifname, sizeof(bss_in.ifname));
			WBD_INFO("%s: bSTA credentials changed. So, apply\n", ifname);
			/* If BH creds NOT applied successfully, try next */
			if (wbd_set_bh_sta_cred_from_bh_bss(&bss_in, bsta_info) == WBDE_OK) {
				WBD_INFO("%s: bSTA credentials updated\n", ifname);
				info->flags |= WBD_INFO_FLAGS_BH_CONFIG_APPLIED;
				if (WBD_IS_CFG_WITH_RESTART(wbd_get_ginfo()->wbd_slave->flags)) {
					/* Need restart */
					ret = 0;
				} else {
					/* If it is without restart, set a flag saying bSTA
					 * credentials changed. In the end, the new credentials
					 * will be applied to all the supplicant conf files
					 */
					info->wbd_slave->flags |=
						WBD_BKT_SLV_FLAGS_BSTA_CREDS_CHANGED;
				}
			} else {
				WBD_WARNING("%s: bSTA credentials update failed\n", ifname);
			}
		} else {
			WBD_DEBUG("%s: bSTA credentials not changed\n", ifname);
			info->flags |= WBD_INFO_FLAGS_BH_CONFIG_APPLIED;
		}
	}

	if (!IS_MAP_BSSINFO_BRCM_VS_FBT_TLV_RCVD(prim_bss->flags)) {
		/* Send FBT Config request since FBT data is not received in M2 */
		wbd_get_ginfo()->wbd_slave->flags |= WBD_BKT_SLV_FLAGS_SEND_FBT_REQ;
	}

	idx = (is_primary_sta || is_primary_non_map_bss) ? 1 : 0;

	/* Update next available free BSS index for main. This will be used to make aux BSS as part
	 * of MLD for whom main link BSS will not be available
	 */
	if (I5_IFR_IS_MAIN_LINK(i5_ifr)) {
		info->wbd_slave->nxt_free_bss_idx = idx;
	}

	/* If Teardown erase all the NVRAMs */
	if (prim_bss->TearDown) {
		WBD_INFO("ifname[%s] Teardown. So Erase all BSS\n", ifname);
		ret = wbd_slave_erase_all_bss(ifname, TRUE);
		if (ret == 0) {
			/* Just do NVRAM commit */
			wbd_do_rc_restart_reboot(WBD_FLG_NV_COMMIT);
		}
		WBD_INFO("Skipping RC restart for teardown ret %d\n", ret);
		/* skipping RC restart by setting the ret value to -1 */
		ret = -1;
		goto end;
	}

	WBD_ASSERT_ARG(i5_ifr->vndr_data, WBDE_INV_ARG);
	ifr_vndr_data = (wbd_ifr_item_t*)i5_ifr->vndr_data;
	i5_dev = (i5_dm_device_type *) WBD_I5LL_PARENT(i5_ifr);

	count_bssinfo_enabled = bssinfo_list->count -
		ieee1905_ctlr_table_get_dis_bss_cnt(bssinfo_list);

	WBD_INFO("ifname[%s] IFR["MACDBG"] Number of enabled BSS in M2[%d] "
		"Number of BSS configured in the radio[%d/MAP[%d]/Non MAP[%d]]. List of ifnames "
		"managed outside of SmartMesh [%s]\n",
		ifname, MAC2STRDBG(i5_ifr->InterfaceId), count_bssinfo_enabled,
		(i5_ifr->BSSNumberOfEntries + ifr_vndr_data->non_map_bss_count),
		i5_ifr->BSSNumberOfEntries, ifr_vndr_data->non_map_bss_count,
		non_map_ifnames);

	/* BSS outside SmartMesh and not part of non_map_ifnames */
	if (ifr_vndr_data->non_map_bss_count) {
		WBD_INFO("Detected %d BSS(es) outside of SmartMesh. Erase all and reconfigure\n",
			ifr_vndr_data->non_map_bss_count);
		goto erase;
	}

	/* If the number of BSS recieved in M2 is not equal to the number of BSS already configured,
	 * erase all the BSS and reconfigure it
	 */
	if (count_bssinfo_enabled < i5_ifr->BSSNumberOfEntries ||
		(WBD_IS_CFG_WITH_RESTART(wbd_get_ginfo()->wbd_slave->flags) &&
		(count_bssinfo_enabled > i5_ifr->BSSNumberOfEntries))) {
		WBD_INFO("Number of BSS in M2[%d] != Number of Smartmesh BSSes[%d]. "
			"Erase all the BSS and reconfigure\n", count_bssinfo_enabled,
			i5_ifr->BSSNumberOfEntries);
		goto erase;
	}

	/* If this interface is main MLO link */
	if (I5_IFR_IS_MAIN_LINK(i5_ifr)) {
		if (wbd_slave_check_and_update_mld_unit_for_mld0(i5_ifr->ifname,
				&mld_unit) != WBDE_OK) {
			mld_unit = DEF_MAP_MLO_MLD_UNIT;
		}

		if (is_primary_sta) {
			/* If it is STA and if the backhaul STA supports MLD, then the
			 * mld_unit for STA should be 0 and for AP it should start from 1
			 */
			if (i5DmFindRUIDInbSTAMLDConf(policy->bsta_mld_conf, i5_ifr->InterfaceId)) {
				mld_unit = 0;
			}
		}
	}

	/* Check if Primary BSS & all Virtual BSS settings are already applied or not */
	bss_count = 0;
	iter_bss = prim_bss;
	while (!dll_end(&((*bssinfo_list).head), (dll_t*)iter_bss)) {

		if (bss_count >= (i5_ifr->BSSNumberOfEntries)) {
			WBD_INFO("Create new bss with index[%d]. BSS count[%d] "
				"Current Number of BSSes[%d]\n",
				idx, bss_count, i5_ifr->BSSNumberOfEntries);
			break;
		}

		if ((iter_bss->AuthType & (IEEE1905_AUTH_SAE | IEEE1905_AUTH_SAE_EXT))) {
			/* Send FBT config Request to get peer FBT nvrams for SAE security */
			wbd_get_ginfo()->wbd_slave->flags |= WBD_BKT_SLV_FLAGS_SEND_FBT_REQ;
		}

		if (idx == 0) {
			WBDSTRNCPY(tmpvif, ifname, sizeof(tmpvif));
			WBDSTRNCPY(vif_prefix, prefix, sizeof(vif_prefix));
		} else {
			snprintf(tmpvif, sizeof(tmpvif), "wl%d.%d", unit, idx);
			snprintf(vif_prefix, sizeof(vif_prefix), "wl%d.%d_", unit, idx);
		}

		if (find_in_list(non_map_ifnames, tmpvif)) {
			WBD_INFO("ifname %s is in list of ifnames managed outside of "
				"SmartMesh [%s]. So, do not compare BSS on this ifname\n",
				tmpvif, non_map_ifnames);
			idx++;
			continue;
		}
		/* Check if the settings is already applied or not */
		wbd_slave_get_mld_unit_for_new_aux_bss(i5_ifr, &iter_bss->ssid, &mld_unit);

		/* If no matching bss found for the ifname, then erase all the BSS and restart
		 * If restart is not required, then create a new BSS.
		 * If the BSS is disabled, then we consider that BSS is present because it will not
		 * be there in I5 BSS list.
		 * We create a forced in active BSS on the disabled BSS if the SSID is matching,
		 * if the BSS is in forced inactive list, then we conside that BSS is present.
		 */
		if (!wbd_ds_get_i5_bss_match_ifname_in_ifr(i5_ifr, tmpvif, NULL) &&
			!i5DmFindForcedInactiveMain(tmpvif) && !iter_bss->disabled) {
			if (WBD_IS_CFG_WITH_RESTART(wbd_get_ginfo()->wbd_slave->flags)) {
				WBD_INFO("No matching bss found for %s. Erase all\n", tmpvif);
				goto erase;
			} else {
				/* Special case: Don't break if bss_enabled NVRAM is 0 and SSID
				 * matches. This is to handle the case where the BSS was disabled
				 * in the previous config and now it is enabled in the new config.
				 */
				if ((blanket_get_config_val_int(vif_prefix, NVRAM_BSS_ENABLED,
					0) == 0) &&
					nvram_match(strcat_r_s(vif_prefix, NVRAM_SSID,
					tmp, sizeof(tmp)), (char *)iter_bss->ssid.SSID)) {
					WBD_INFO("Found disabled BSS %s with matching SSID. "
						"Allowing BSS state toggle\n", tmpvif);
				} else {
					WBD_INFO("No matching bss found for %s. Create new\n",
						tmpvif);
					break;
				}
			}
		}

		if (!wbd_slave_same_bss_setting(tmpvif, vif_prefix, iter_bss, idx ? 0 : 1, i5_ifr,
			&mld_unit, idx, policy)) {
			WBD_INFO("%s: Applying config need erasing all BSS and restart\n", tmpvif);
			goto erase;
		}
		if (iter_bss->disabled) {
			list_change = wbd_slave_remove_ifname_from_list(tmpvif, WBD_NVRAM_IFNAMES);
		} else {
			list_change = wbd_slave_add_ifname_to_list(tmpvif, WBD_NVRAM_IFNAMES);
			if (mld_unit >= 0) {
				i5_dev->mld_nlinks[mld_unit]++;
			}
		}
		if (list_change == WBDE_OK) {
			info->flags |= WBD_INFO_FLAGS_BSD_RELOAD;
		}
		WBD_INFO("bss %s ifname[%s] vif[%s] Prefix[%s] Same setting ret[%d]\n",
			iter_bss->disabled ? "disabled" : "enabled",
			ifname, tmpvif, vif_prefix, ret);
		/* Update the map flags based on the BSS info recieved on M2. This is done
		 * beacuse we do not update the NVRAM "map" with guest bit flag. So, the BSS
		 * in interface list now contains only the fronthaul and backhaul details.
		 * We can get guest bit flag from BSS info which we got in M2.
		 */
		wbd_slave_update_mapflags_from_bss_info(i5_ifr, iter_bss);

		iter_bss = ((ieee1905_client_bssinfo_type *)dll_next_p((dll_t*)iter_bss));
		idx++;
		bss_count++;
	}

	/* Update next available free BSS index for main. This will be used to make aux BSS as part
	 * of MLD for whom main link BSS will not be available
	 */
	if (I5_IFR_IS_MAIN_LINK(i5_ifr)) {
		info->wbd_slave->nxt_free_bss_idx = idx;
	}

	WBD_INFO("Current BSS count[%d] Smartmesh BSS count[%d] Total BSS in M2 [%d]\n",
		bss_count, i5_ifr->BSSNumberOfEntries, count_bssinfo_enabled);

	/* If the loop exited before bssinfo list is over, create new BSSes */
	if (bss_count < count_bssinfo_enabled) {
		next_bss = iter_bss;
		goto apply;
	} else if (bss_count < i5_ifr->BSSNumberOfEntries) {
		//TODO: delete the BSSes removed from config
	}

	/* If Primary BSS & all Virtual BSS settings are already applied, nothing to be done */
	WBD_INFO("ifname[%s] Prefix[%s] All BSS has same settings ret[%d]\n", ifname, prefix, ret);
	goto end;

erase :
	/* Erase all the BSS on this interface */
	ret = wbd_slave_erase_all_bss(ifname, FALSE);
	/* Unset the DPP relay flag so that DPP relay mode will be set again */
	i5_ifr->self_data->self_flags &= ~I5_IFR_SELF_FLAG_DPP_RELAY_SET;
	ifr_vndr_data->non_map_bss_count = 0;

	if (I5_IFR_IS_MAIN_LINK(i5_ifr)) {
		/* Clear SSID to MLD unit mapping list */
		wbd_ds_glist_cleanup(&info->wbd_slave->ssid_mld_unit_map);
		wbd_ds_glist_init(&info->wbd_slave->ssid_mld_unit_map);
	}

	/* If the primary is Backhaul STA then we can apply the backhaul BSS credentials to the STA
	 * if it finds a backhaul BSS. But, we dont want this code if we are running the
	 * certification tests because, each device will have different backhaul BSS credentials
	 */
	if (WBD_IS_MAP_CERT(info->flags)) {
		goto apply;
	}

	if (!is_primary_sta) {
		wbd_slave_remove_ifname_from_list(ifname, NVRAM_MAP_BHSTA_IFNAMES);
		goto apply;
	}

	/* Get the list of default backhaul STAs which are created already */
	bh_sta_list = nvram_safe_get(NVRAM_MAP_BHSTA_IFNAMES);

	foreach_iglist_item(iter_bss, ieee1905_client_bssinfo_type, *bssinfo_list) {
		if (I5_IS_BSS_BACKHAUL(iter_bss->map_flag)) {
			backhaul_bss_found = TRUE;
			break;
		}
	}
	if (!backhaul_bss_found && !find_in_list(bh_sta_list, ifname)) {
		/* If the interface is not going have backhaul BSS, configure primary as AP */
		blanket_nvram_prefix_unset(prefix, NVRAM_MAP);
		blanket_nvram_prefix_set(prefix, NVRAM_MODE, "ap");
		WBD_INFO("ifname[%s] prefix[%s] backhaul_bss_found[%d] bh_sta_list[%s] "
			"unset %s%s and set %s%s to ap\n",
			ifname, prefix, backhaul_bss_found, bh_sta_list,
			prefix, NVRAM_MAP, prefix, NVRAM_MODE);
	} else {
		/*
		 * If backhaul credentials are received than the backhaul credential will be
		 * applied to the interface and the ifnames listed in NVRAM_MAP_BHSTA_IFNAMES.
		 * Hence add the ifname to NVRAM_MAP_BHSTA_IFNAMES and set wlx_bssid nvram.
		 */
		if (!find_in_list(non_map_ifnames, ifname)) {
			struct ether_addr bssid;
			bzero(&bssid, sizeof(bssid));

			WBD_INFO("ifname[%s] prefix[%s] backhaul_bss_found[%d] bh_sta_list[%s] \n",
					ifname, prefix, backhaul_bss_found, bh_sta_list);
			wbd_slave_add_ifname_to_list(ifname, NVRAM_MAP_BHSTA_IFNAMES);
			wbd_slave_store_bssid_nvram(prefix, (unsigned char*)&bssid, 0);
		}
	}

apply:
	/* get all lan ifnames */
	if ((ifnames_list = ieee1905_get_all_lanifnames_list()) == NULL) {
		WBD_ERROR("lanX_ifnames are empty\n");
		goto end;
	}

	/* If the restart required is set, then when it comes here the restart is required. So,
	 * set the variable so that it will restart
	 */
	if (WBD_IS_CFG_WITH_RESTART(info->wbd_slave->flags)) {
		WBD_INFO("%s: Setting restart required\n", ifname);
		ret = 0;
	}

	if (wbd_slave_check_and_update_mld_unit_for_mld0(ifname, &mld_unit) != WBDE_OK) {
		mld_unit = DEF_MAP_MLO_MLD_UNIT;
	}

	if (is_primary_sta && I5_IFR_IS_MAIN_LINK(i5_ifr)) {
		/* If it is STA and if the backhaul STA supports MLD, then the
		 * mld_unit for STA should be 0 and for AP it should start from 1
		 */
		if (i5DmFindRUIDInbSTAMLDConf(policy->bsta_mld_conf, i5_ifr->InterfaceId)) {
			mld_unit = 0;
		}
	}

	if (next_bss) {
		iter_bss = next_bss;
	} else {
		iter_bss = prim_bss;
		idx = (is_primary_sta || is_primary_non_map_bss) ? 1 : 0;
	}
	/* Save backhaul SSID upfront to configure WPS */
	bh_iter_bss = iter_bss;
	while (!dll_end(&((*bssinfo_list).head), (dll_t*)bh_iter_bss)) {
		if (I5_IS_BSS_BACKHAUL(bh_iter_bss->map_flag)) {
			blanket_nvram_prefix_set(NULL, NVRAM_MAP_BH_SSID,
				(char *)bh_iter_bss->ssid.SSID);
			blanket_nvram_prefix_set(NULL, NVRAM_MAP_BH_PASSPHRASE,
				(char *)bh_iter_bss->NetworkKey.key);
			break;
		}
		bh_iter_bss = ((ieee1905_client_bssinfo_type *)dll_next_p((dll_t*)bh_iter_bss));
	}

	/* Apply Settings for Primary BSS & all Virtual BSS */
	while (!dll_end(&((*bssinfo_list).head), (dll_t*)iter_bss)) {

		int is_pseudo = FALSE;

		if ((iter_bss->AuthType & (IEEE1905_AUTH_SAE | IEEE1905_AUTH_SAE_EXT))) {
			/* Send FBT config Request to get peer FBT nvrams for SAE security */
			wbd_get_ginfo()->wbd_slave->flags |= WBD_BKT_SLV_FLAGS_SEND_FBT_REQ;
		}

		/* Apply settings on first BSS (primary interface if its not STA) */
		if (idx == 0) {
			i5_dm_bss_type *i5_bss = NULL;
			wbd_slave_get_mld_unit_for_new_aux_bss(i5_ifr, &iter_bss->ssid, &mld_unit);

			/* We are in a special case where the AUX BSS are present for a SSID but
			 * the corresponding BSS on MAIN link is not available. For forming a
			 * MLD, BSS in main is required. So, for that we need to create a BSS in
			 * main and set a NVRAM named forced_inactive where it will not beacon
			 */
			if (!I5_IFR_IS_MAIN_LINK(i5_ifr) && I5_IS_IFR_MLO_ENAB(i5_ifr->flags) &&
				i5_ifr_main && (mld_unit == -1) &&
				wbd_slave_is_mlo_possible_for_ifr_and_ssid(
				&policy->agent_ap_mld_conf, &iter_bss->ssid, i5_ifr->InterfaceId,
				NULL)) {
				/* Create a dummy BSS on main and get the MLD unit */
				if (wbd_slave_create_dummy_bss_in_main_for_aux_mld(i5_ifr_main,
					iter_bss, &info->wbd_slave->nxt_free_bss_idx, &mld_unit,
					ifnames_list) == -1) {
					WBD_INFO("%s: Unexpected. Could not find free BSS on MAIN "
						"to form MLD continue without MLO\n", ifname);
				} else {
					WBD_INFO("%s: Reconfig is required because dummy BSS got "
						"created by setting forced_inactive\n", ifname);
				}
			}

			if (!I5_IFR_IS_MAIN_LINK(i5_ifr) && I5_IS_IFR_MLO_ENAB(i5_ifr->flags) &&
				(mld_unit != 0)) {
				char *mld0_ptr = nvram_safe_get("mld0_ifnames");
				if (strlen(mld0_ptr) && find_in_list(mld0_ptr, ifname)) {
					/* Primary always comes up as MLD. So, if we change the
					 * mld_unit of primary to other than 0 or -1 is
					 * actually means removing BSS from an existing MLD.
					 * To remove BSS from MLD, restart is required.
					 */
					WBD_INFO("Reconfig MLD NLINKS is required because "
						" we are removing  a BSS[%s] from mld0_ifnames"
						" to set mld_unit\n", ifname);
					info->wbd_slave->flags |=
						WBD_BKT_SLV_FLAGS_MLD_NLINKS_RECONFIG;
				}
			}

			wbd_slave_set_mldx_ifnames(ifname, iter_bss, i5_ifr, &mld_unit, 0, policy,
				&is_pseudo);
			if (iter_bss->disabled) {
				list_change = wbd_slave_remove_ifname_from_list(ifname,
					WBD_NVRAM_IFNAMES);
			} else {
				list_change = wbd_slave_add_ifname_to_list(ifname,
					WBD_NVRAM_IFNAMES);
				i5_bss = wbd_slave_add_bss_to_ieee1905(ifname, prefix,
					ifname, prefix, iter_bss, mld_unit, is_pseudo);
				if (i5_bss) {
					wbd_slave_update_bss_config(ifname, prefix, iter_bss,
						i5_bss);
					I5_BSS_SET_BSS_ADDED_TO_HAPD(i5_bss);
					if (mld_unit >= 0) {
						i5_dev->mld_nlinks[mld_unit]++;
					}
				}
			}
			if (list_change == WBDE_OK) {
				info->flags |= WBD_INFO_FLAGS_BSD_RELOAD;
			}
			wbd_slave_apply_default_ap_nvrams(ifname, prefix, iter_bss, i5_bss);

			WBD_INFO("bss %s ifname[%s] Prefix[%s] Applied Settings\n",
				iter_bss->disabled ? "disabled" : "enabled",
				ifname, prefix);
			iter_bss = (ieee1905_client_bssinfo_type *)
				dll_next_p((dll_t*)iter_bss);
			idx++;
			continue;
		}

		/* Check the vifs which is free */
		for (; idx < WBD_MAX_POSSIBLE_VIRTUAL_BSS; idx++) {
			snprintf(tmpvif, sizeof(tmpvif), "wl%d.%d", unit, idx);

			/* Do not create BSS on this ifname if this ifname is present in non map
			 * BSS ifname list
			 */
			if (find_in_list(non_map_ifnames, tmpvif)) {
				WBD_INFO("ifname %s is in list of ifnames managed outside of "
					"SmartMesh [%s]. So, do not create BSS on this ifname\n",
					tmpvif, non_map_ifnames);
				continue;
			}

			wbd_slave_erase_bss(tmpvif, idx, FALSE);

			wbd_slave_get_mld_unit_for_new_aux_bss(i5_ifr, &iter_bss->ssid,
				&mld_unit);

			/* We are in a special case where the AUX BSS are present for a SSID but
			 * the corresponding BSS on MAIN link is not available. For forming a
			 * MLD, BSS in main is required. So, for that we need to create a BSS in
			 * main and set a NVRAM named forced_inactive where it will not beacon
			 */
			if (!I5_IFR_IS_MAIN_LINK(i5_ifr) && I5_IS_IFR_MLO_ENAB(i5_ifr->flags) &&
				i5_ifr_main && (mld_unit == -1) &&
				wbd_slave_is_mlo_possible_for_ifr_and_ssid(
				&policy->agent_ap_mld_conf, &iter_bss->ssid, i5_ifr->InterfaceId,
				NULL)) {
				/* Create a dummy BSS on main and get the MLD unit */
				if (wbd_slave_create_dummy_bss_in_main_for_aux_mld(i5_ifr_main,
					iter_bss, &info->wbd_slave->nxt_free_bss_idx, &mld_unit,
					ifnames_list) == -1) {
					WBD_INFO("%s: Unexpected. Could not find free BSS on MAIN "
						"to form MLD continue without MLO\n", tmpvif);
				} else {
					WBD_INFO("%s: Reconfig is required because dummy BSS got "
						"created by setting forced_inactive\n", tmpvif);
					info->wbd_slave->flags |=
						WBD_BKT_SLV_FLAGS_MLD_NLINKS_RECONFIG;
				}
			}

			wbd_create_vif(unit, idx);
			add_to_list(tmpvif, ifnames_list,
				ieee1905_calc_lanifnames_list_bufsize());
			WBD_INFO("%s is added to ifnames_list (%s)\n",
				tmpvif, ifnames_list);
			/* If repeater is Ethernet onboarded and the current BSS is
				* backhaul extract backhaul STA credentials from it and apply
				* it on all the backhaul STAs
				*/
			if (I5_IS_BSS_BACKHAUL(iter_bss->map_flag) &&
				!WBD_IS_BH_CONFIG_APPLIED(info->flags) &&
				!I5_TOPO_IS_BH_TYPE_WIRELESS(i5_topology)) {
				/* If BH creds NOT applied successfully, try next */
				if (wbd_set_bh_sta_cred_from_bh_bss(NULL, iter_bss) == WBDE_OK) {
					info->flags |= WBD_INFO_FLAGS_BH_CONFIG_APPLIED;
				}
			}
			snprintf(vif_prefix, sizeof(vif_prefix), "%s_", tmpvif);
			wbd_slave_set_mldx_ifnames(tmpvif, iter_bss,
				i5_ifr, &mld_unit, idx, policy, &is_pseudo);
			if (iter_bss->disabled) {
				list_change = wbd_slave_remove_ifname_from_list(tmpvif,
					WBD_NVRAM_IFNAMES);
			} else {
				list_change = wbd_slave_add_ifname_to_list(tmpvif,
					WBD_NVRAM_IFNAMES);
				wbd_slave_add_bss_to_ieee1905(ifname, prefix,
					tmpvif, vif_prefix, iter_bss, mld_unit, is_pseudo);
				if (mld_unit >= 0) {
					i5_dev->mld_nlinks[mld_unit]++;
				}
			}
			if (list_change == WBDE_OK) {
				info->flags |= WBD_INFO_FLAGS_BSD_RELOAD;
			}
			wbd_slave_apply_default_ap_nvrams(tmpvif, vif_prefix, iter_bss, NULL);
			WBD_INFO("bss %s ifname[%s] Prefix[%s] Applied Settings\n",
				iter_bss->disabled ? "disabled" : "enabled",
				tmpvif, vif_prefix);
			idx++;
			break;
		}

		iter_bss = ((ieee1905_client_bssinfo_type *)dll_next_p((dll_t*)iter_bss));
	}

	if (I5_IFR_IS_MAIN_LINK(i5_ifr)) {
		info->wbd_slave->nxt_free_bss_idx = idx;
	}

end:

	/* Apply the MLD configuration for bSTA.
	 * Note: i5_ifr can be NULL here
	 */
	if (is_primary_sta && i5_ifr && !find_in_list(non_map_ifnames, ifname)) {
		if (wbd_slave_apply_bsta_mld_config(i5_ifr, policy, NULL) == 0) {
			WBD_INFO("%s: Restart is required becuase of change in bSTA MLD config\n",
				ifname);
			ret = 0;
		}
	}

	/* If the M2 has both 802.1Q default settings and traffic separation policy, apply it */
	if (policy_type & (MAP_POLICY_TYPE_FLAG_TS_8021QSET | MAP_POLICY_TYPE_FLAG_TS_POLICY)) {
		if (wbd_slave_process_traffic_separation_policy(policy, policy_type) == 0) {
			if (WBD_IS_CFG_WITH_RESTART(wbd_get_ginfo()->wbd_slave->flags)) {
				ret = 0;
			}
		}
	}

	if (!ret) {
		if (!strncmp(ifname, WBD_PRIM_IFNAME_0, strlen(WBD_PRIM_IFNAME_0))) {
			info->flags |= WBD_INFO_FLAGS_RC_RESTART_WL0;
		} else if (!strncmp(ifname, WBD_PRIM_IFNAME_1, strlen(WBD_PRIM_IFNAME_1))) {
			info->flags |= WBD_INFO_FLAGS_RC_RESTART_WL1;
		} else if (!strncmp(ifname, WBD_PRIM_IFNAME_2, strlen(WBD_PRIM_IFNAME_2))) {
			info->flags |= WBD_INFO_FLAGS_RC_RESTART_WL2;
		}
	}
	if (!bssinfo_list) {
		if (i5DmIsM2ReceivedByAllWirelessInterfaces()) {
			i5_config_type *i5_config = (i5_config_type *)ieee1905_get_i5_config();

			blanket_nvram_prefix_set(NULL, NVRAM_MAP_ONBOARDED, "1");
			blanket_nvram_prefix_unset(NULL, NVRAM_WPS_ON_STA);
			wbd_unset_dpp_nvrams(WBD_HS_MAP_BHSTA_PREFIX);

			if (!wbd_slave_is_bsta_mld_config_valid()) {
				WBD_ERROR("This kind of Backhaul STA MLD configuration is not "
					"supported\n");
			}

			WBD_INFO("M2 message is received by all the interfaces hence"
				" setting map onboarded to 1, and unsetting "
				"nvram wps_on_sta\n");
			if (I5_IS_RESTART_REQUIRED(i5_config->flags)) {
				WBD_INFO("Creating rc restart timer ifname[%s] "
					"wbd_info flags[0x%x]\n", ifname, info->flags);
				ret = wbd_slave_create_rc_restart_timer(info);
			} else if (!WBD_IS_CFG_WITH_RESTART(wbd_get_ginfo()->wbd_slave->flags)) {
				int is_added = FALSE;

				/* First save the configurations to nvram */
				nvram_commit();

				/* If the bSTA credentials changed, then update the supplicant
				 * conf file of all the interfaces
				 */
				if (WBD_IS_BKT_SLV_BSTA_CREDS_CHANGED(info->wbd_slave->flags)) {
					wpa_supp_map_apply_creds_to_all_supp(NULL,
						WPA_CONNECTION_TYPE_DPP);
					info->wbd_slave->flags &=
						~WBD_BKT_SLV_FLAGS_BSTA_CREDS_CHANGED;
				}

				/* Create DPP TCP server */
				ret = wbd_slave_enable_dpp_relay(info);
				WBD_ASSERT();

				wbd_slave_check_start_restart_hostapd(&is_added);
				wbd_slave_update_bss_config_to_hostapd();
				wbd_slave_add_new_bss_to_hostapd(&is_added);
				wbd_slave_apply_map_iovars();
				wbd_slave_init_all_slave_items(FALSE);
				wbd_slave_check_start_acsd();
				if (I5_IS_TS_POLICY_CHANGED(i5_config->self_flags)) {
					i5_config->self_flags &=
						~I5_CFG_SELF_FLAG_TS_POLICY_CHANGED;
					wbd_slave_apply_traffic_separation_policy();
				}
				if (info->flags & WBD_INFO_FLAGS_BSD_RELOAD) {
					info->flags &= ~WBD_INFO_FLAGS_BSD_RELOAD;
					wbd_slave_create_bsd_reload_timer(info);
				}
				if (is_added) {
					/* Create timer for Slave to Send Reload command to QMD */
					wbd_slave_create_qmd_reload_timer(info);
					wbd_slave_create_wps_pbcd_restart_timer(info);
					/* Check MLD NLINKS Reconfiguration required or not  */
					if (WBD_IS_MLD_NLINKS_RECONFIG(info->wbd_slave->flags)) {
						wbd_slave_reconfig_bss_mldunit_mldnlinks(info);
					}
				}
			}
			if (info->wbd_slave->unsuccessful_assoc_config.report_flag &
				MAP_UNSUCCESSFUL_ASSOC_FLAG_REPORT) {
				/* Create interface specific Hostapd Control Handle */
				wbd_slave_open_hapd_control_port(info);
			}
		}
	}
	WBD_EXIT();
	return ret;
}

/* Add AP link to the MLD */
static bool
wbd_slave_add_ap_mld_link(i5_dm_interface_type *i5_ifr, i5_dm_bss_type *i5_bss)
{
	bool need_restart = FALSE;
	int8 mld_unit;
	char nvname[NVRAM_MAX_PARAM_LEN], strmld_unit[WBD_MAX_BUF_16], prefix[IFNAMSIZ+2], *nvval;
	char tmp[NVRAM_MAX_PARAM_LEN];
	i5_dm_network_topology_type *i5_topology;
	i5_agent_ap_mld_conf_t *agent_ap_mld;
	wbd_slave_ssid_mldunit_map_t *ssid_mldunit;
	WBD_ENTER();

	/* Get MLD unit from the SSID to MLD unit mapping table. We are adding only the new link to
	 * an already existing MLD for now. We cannot add new MLD as we don't know the mld_unit
	 */
	ssid_mldunit = wbd_slave_find_ssid_in_ssid_mldunit_map(&i5_bss->ssid);
	mld_unit = ssid_mldunit ? ssid_mldunit->mld_unit : -1;

	if (mld_unit == -1) {
		WBD_WARNING("mld_unit for SSID %s is not available. Cannot configure\n",
			(char*)i5_bss->ssid.SSID);
		goto end;
	}

	i5_topology = ieee1905_get_datamodel();
	agent_ap_mld = i5DmFindSSIDInApMLDConf(&i5_topology->agent_ap_mld_conf, &i5_bss->ssid);
	if (agent_ap_mld == NULL) {
		WBD_WARNING("SSID[%s] not found in Agent AP MLD Configuration\n",
			(char*)i5_bss->ssid.SSID);
		goto end;
	}

	snprintf(prefix, sizeof(prefix), "%s_", i5_bss->ifname);

	/* Add ifname to mldx_ifnames */
	snprintf(nvname, sizeof(nvname), "mld%d_ifnames", mld_unit);
	if (wbd_slave_add_ifname_to_list(i5_bss->ifname, nvname) == 0) {
		WBD_INFO("%s : Enable MLO for SSID %s as the MLO Config not present\n",
			i5_bss->ifname, i5_bss->ssid.SSID);
	}

	/* set wlx.y_mld_unit */
	nvval = nvram_get(strcat_r_s(prefix, NVRAM_MLD_UNIT, tmp, sizeof(tmp)));
	if (!nvval || ((int)strtol(nvval, NULL, 0) != mld_unit)) {
		snprintf(strmld_unit, sizeof(strmld_unit), "%d", mld_unit);
		blanket_nvram_prefix_set(prefix, NVRAM_MLD_UNIT, strmld_unit);
		WBD_INFO("%s%s=%s\n", prefix, NVRAM_MLD_UNIT, strmld_unit);
	}

	/* If the agent adds a new BSS to a MLD, it needs restart. That is why if the prev_mld_unit
	 * which is set while removing the link is not equal to the new MLD unit, then issuing
	 * restart
	 */
	if (i5_bss->prev_mld_unit != mld_unit) {
		WBD_INFO("Restart is required bcoz prev_mld_unit[%d] != mld_unit[%d]\n",
			i5_bss->prev_mld_unit, mld_unit);
		need_restart = TRUE;
	}

	/* Set BSS strucure accordingly */
	i5_bss->mld_unit = mld_unit;
	i5_bss->flags |= I5_BSS_FLAG_MLO_ENAB;
	i5_bss->flags &= ~I5_BSS_FLAG_PSEUDO_MLO_ENAB;

	/* Add the new affliated AP to the list so that when the agent sends AP MLD configuration
	 * TLV, it is included
	 */
	(void)i5DmNewAffliatedAP(agent_ap_mld, i5_ifr->InterfaceId, i5_bss->BSSID, i5_ifr->link_id);

	/* Store the MLD address in BSS structure */
	eacopy(agent_ap_mld->ap_mld_mac, i5_bss->mld_addr);

	if (!need_restart) {
		/* Add the link in firmware */
		blanket_mlo_add_del_link(i5_bss->ifname, TRUE);
		nvram_commit();
	}

	WBD_INFO("Added Affiliated AP["MACF"] to AP MLD SSID[%s] MLD["MACF"]\n",
		ETHERP_TO_MACF(i5_bss->BSSID), (char*)i5_bss->ssid.SSID,
		ETHERP_TO_MACF(i5_bss->mld_addr));

end:
	WBD_EXIT();
	return need_restart;
}

/* Remove AP link from MLD */
static void
wbd_slave_remove_ap_mld_link(i5_dm_bss_type *i5_bss)
{
	WBD_ENTER();

	/* Remove ifname from mldx_ifnames */
	if (wbd_slave_remove_ifname_from_mldxifnames(i5_bss->ifname) == 0) {
		WBD_INFO("%s : Disable MLO for SSID %s as the MLO Config not present\n",
			i5_bss->ifname, i5_bss->ssid.SSID);
	}

	/* Set BSS strucure accordingly */
	i5_bss->prev_mld_unit = i5_bss->mld_unit;
	i5_bss->mld_unit = I5_INVALID_MLD_UNIT;
	i5_bss->flags &= ~I5_BSS_FLAG_MLO_ENAB;
	bzero(i5_bss->mld_addr, sizeof(i5_bss->mld_addr));

	/* Free the affliated AP from the list so that when the agent sends AP MLD configuration
	 * TLV, it is not included
	 */
	i5DmFreeAffliatedAP(&i5_bss->ssid, i5_bss->BSSID);

	/* Remove the link in firmware */
	blanket_mlo_add_del_link(i5_bss->ifname, FALSE);
	nvram_commit();

	WBD_INFO("Removed Affiliated AP["MACF"] from AP MLD SSID[%s]\n",
		ETHERP_TO_MACF(i5_bss->BSSID), (char*)i5_bss->ssid.SSID);

	WBD_EXIT();
}

/* Reconfigure AP MLD configuration in a interface. This is used to Add or remove Affiliated AP(s)
 * from an existing AP MLD
 */
static bool
wbd_slave_reconfigure_ap_mld_for_ifr(i5_dm_interface_type *i5_ifr)
{
	bool is_mlo_enabled = FALSE, need_restart = FALSE;
	i5_dm_bss_type *i5_bss;
	ieee1905_glist_t *agent_ap_mld_conf =
		(&(((i5_config_type*)ieee1905_get_i5_config())->policyConfig.agent_ap_mld_conf));
	WBD_ENTER();

	/* For each BSS in the interface */
	foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr->bss_list) {

		/* First check whether the MLO is enabled for the SSID or not in the new config */
		if (i5DmFindAPMLDAndRUIDInApMLDConfForSSIDAndRUID(agent_ap_mld_conf,
			&i5_bss->ssid, i5_ifr->InterfaceId, NULL, NULL)) {
			is_mlo_enabled = TRUE;
		}

		WBD_INFO("for SSID %s BSS:%s "MACF" found. MLD Unit %d MLO %sEnabled in new "
			"config\n",
			(char*)i5_bss->ssid.SSID, i5_bss->ifname,
			ETHERP_TO_MACF(i5_bss->BSSID), i5_bss->mld_unit,
			is_mlo_enabled ? "" : "Not ");

		if (is_mlo_enabled) {
			/* MLO Should be enabled. Enable it if not enabled */
			if (!I5_BSS_IS_MLO_ENAB(i5_bss)) {
				if (wbd_slave_add_ap_mld_link(i5_ifr, i5_bss) == TRUE) {
					need_restart = TRUE;
				}
			} else {
				WBD_DEBUG("%s is present in mld%d_ifnames as expected\n",
					i5_bss->ifname, i5_bss->mld_unit);
			}
		} else {
			/* MLO Should not be enabled. Disabled it if it is not disabled */
			if (I5_BSS_IS_MLO_ENAB(i5_bss)) {
				wbd_slave_remove_ap_mld_link(i5_bss);
			} else {
				WBD_DEBUG("%s: MLO is disabled as expected\n", i5_bss->ifname);
			}
		}
	}

	WBD_EXIT();
	return need_restart;
}

/* Reconfigure AP MLD configuration. This gets called when agent receives AP MLD Configuration
 * Request message from controller. This is used to Add or remove Affiliated AP(s) from an existing
 * AP MLD
 */
void
wbd_slave_reconfigure_ap_mld()
{
	bool need_restart = FALSE;
	int ret = WBDE_OK;
	i5_dm_device_type *i5_device;
	i5_dm_interface_type *i5_ifr;
	wbd_info_t *info = wbd_get_ginfo();
	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_device, &ret);
	WBD_INFO("Reconfigure AP MLD\n");

	/* Go through each interface */
	foreach_i5glist_item(i5_ifr, i5_dm_interface_type, i5_device->interface_list) {

		if (wbd_slave_reconfigure_ap_mld_for_ifr(i5_ifr) == TRUE) {
			need_restart = TRUE;
		}
	}

	if (need_restart) {
		wbd_slave_create_rc_restart_timer(info);
	}

end:
	WBD_EXIT();
}

/* Reconfigure bSTA MLD configuration. This gets called when agent receives bSTA MLD Configuration
 * Request message from controller
 */
void
wbd_slave_reconfigure_bsta_mld()
{
	bool need_restart = FALSE;
	int ret = WBDE_OK;
	i5_dm_device_type *i5_device;
	i5_dm_interface_type *i5_ifr, *i5_main_ifr;
	wbd_info_t *info = wbd_get_ginfo();
	ieee1905_policy_config *policy = &((i5_config_type*)ieee1905_get_i5_config())->policyConfig;
	wbd_mld_reconfig_op_type_t op_type = NONE;
	WBD_ENTER();

	WBD_ASSERT_ARG(policy, WBDE_INV_ARG);

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_device, &ret);
	WBD_INFO("Reconfigure bSTA MLD\n");

	i5_main_ifr = i5DmFindMainMLOLinkInterfaceInDevice(i5_device);
	if (i5_main_ifr && I5_IS_BSS_STA(i5_main_ifr->mapFlags)) {
		/* Add or remove MLO link based on the policy */
		if (wbd_slave_apply_bsta_mld_config(i5_main_ifr, policy, &op_type) == 0) {
			if (I5_IS_MAP_CERT(((i5_config_type *)ieee1905_get_i5_config())->flags)) {
				blanket_nvram_prefix_set(i5_main_ifr->prefix,
					NVRAM_MAP_LINK_REMOVED, (op_type == DEL_LINK) ? "1" : "0");
				nvram_commit();
			}
			need_restart = TRUE;
		}
	}

	/* Go through each bSTA */
	foreach_i5glist_item(i5_ifr, i5_dm_interface_type, i5_device->interface_list) {

		if (!I5_IS_BSS_STA(i5_ifr->mapFlags) || (i5_ifr == i5_main_ifr)) {
			continue;
		}

		/* Add or remove MLO link based on the policy */
		op_type = NONE;
		if (wbd_slave_apply_bsta_mld_config(i5_ifr, policy, &op_type) == 0) {
			if (I5_IS_MAP_CERT(((i5_config_type *)ieee1905_get_i5_config())->flags)) {
				blanket_nvram_prefix_set(i5_ifr->prefix,
					NVRAM_MAP_LINK_REMOVED, (op_type == DEL_LINK) ? "1" : "0");
				nvram_commit();
			}
			need_restart = TRUE;
		}
	}

	if (!wbd_slave_is_bsta_mld_config_valid()) {
		WBD_ERROR("This kind of Backhaul STA MLD configuration is not supported\n");
	}

	if (need_restart) {
		wbd_slave_create_rc_restart_timer(info);
	}

end:
	WBD_EXIT();
}

/* Check if the backhaul STA is weak or not */
static int
wbd_slave_is_backhaul_sta_weak(wbd_info_t *info, i5_dm_clients_type *i5_sta, int *out_weak_flag)
{
	int isweak = FALSE, fail_cnt = 0;
	uint32 adj_mcs_phyrate = 0;
	wbd_weak_sta_metrics_t sta_stats;
	wbd_weak_sta_policy_t *policy;
	wbd_assoc_sta_item_t* sta;
	WBD_ENTER();

	policy = &info->wbd_slave->metric_policy_bh;
	sta = (wbd_assoc_sta_item_t*)i5_sta->vndr_data;

	/* Using tx_rate directly because, if the tx_rate drops drastically,
	 * the mcs_phyrate is not getting updated.
	 * Adjust MCS phyrate by filtering bogus tx_rate
	 */
	adj_mcs_phyrate = ((sta->stats.tx_rate < WBD_BK_MAX_DATA_RATE) &&
		(sta->stats.tx_rate > WBD_BK_MIN_PHYRATE)) ? sta->stats.tx_rate : 0;

	WBD_INFO("STA["MACDBG"] RSSI[%d] ReportedRSSI[%d] tx_rate[%d] adj_mcs_phyrate[%d] "
		"datarate[%d] tx_failures[%d] PolicyFlag[0x%x] t_IdleRate[%d] t_RSSI[%d] "
		"t_hysterisis[%d] t_txrate[%d] t_txfailure[%d]\n",
		MAC2STRDBG(i5_sta->mac), sta->stats.rssi, sta->last_weak_rssi,
		(int)sta->stats.tx_rate, adj_mcs_phyrate, sta->stats.idle_rate,
		sta->stats.tx_failures, policy->flags, policy->t_idle_rate, policy->t_rssi,
		policy->t_hysterisis, policy->t_tx_rate, policy->t_tx_failures);

	/* Fill STA Stats, which needs to be compared for Weak Client Indentification */
	bzero(&sta_stats, sizeof(sta_stats));
	sta_stats.idle_rate = sta->stats.idle_rate;
	sta_stats.rssi = sta->stats.rssi;
	sta_stats.last_weak_rssi = sta->last_weak_rssi;
	sta_stats.tx_rate = adj_mcs_phyrate;
	sta_stats.tx_failures = sta->stats.tx_failures;

	/* Common algo to compare STA Stats and Thresholds, & identify if STA is Weak or not */
	isweak = wbd_weak_sta_identification((struct ether_addr*)&i5_sta->mac, &sta_stats,
		&info->wbd_slave->metric_policy_bh, &fail_cnt, out_weak_flag);

	if (isweak) {
		WBD_INFO("Found Weak STA["MACDBG"] fail_cnt=%d sta_rule_met=0x%X\n",
			MAC2STRDBG(i5_sta->mac), fail_cnt,
			out_weak_flag ? *out_weak_flag : 0);
	}

	WBD_EXIT();
	return isweak;
}

/* Process backhaul STA */
static void
wbd_slave_check_backhaul_weak_sta(wbd_info_t *info, i5_dm_clients_type *i5_sta)
{
	int ret = WBDE_OK, weak_flag;
	wbd_assoc_sta_item_t* sta;
	i5_dm_device_type *i5_controller_device = NULL;
	i5_dm_interface_type *i5_ifr;
	i5_dm_bss_type *i5_bss;
	WBD_ENTER();

	sta = (wbd_assoc_sta_item_t*)i5_sta->vndr_data;
	WBD_SAFE_GET_I5_CTLR_DEVICE(i5_controller_device, &ret);

	if (wbd_slave_is_backhaul_sta_weak(info, i5_sta, &weak_flag) == TRUE) {
		/* If its already weak, don't inform to Controller */
		if (sta->status != WBD_STA_STATUS_WEAK) {
			ret = ieee1905_send_assoc_sta_link_metric(i5_controller_device,
				i5_sta);
			if (ret == 0) {
				sta->status = WBD_STA_STATUS_WEAK;
			}
		}
	} else {
		/* Not weak. So check if its already weak */
		if (sta->status == WBD_STA_STATUS_WEAK) {
			sta->status = WBD_STA_STATUS_NORMAL;
		}

		/* If the STA is not weak and if it is 2G backhaul STA, then inform the conrtoller
		 * if the RSSI is too strong to consider 5G Backhaul
		 */
		i5_bss = (i5_dm_bss_type*)WBD_I5LL_PARENT(i5_sta);
		i5_ifr = (i5_dm_interface_type*)WBD_I5LL_PARENT(i5_bss);
		/* Block strong client for MLO clients */
		if (I5_CLIENT_IS_MLO(i5_sta) && I5_BSS_IS_MLO_ENAB(i5_bss)) {
			WBD_DEBUG("%s: bSTA["MACF"] and bhBSS["MACF"] is MLO. So do not send "
				"STRONG_CLIENT\n", i5_ifr->ifname, ETHERP_TO_MACF(i5_sta->mac),
				ETHERP_TO_MACF(i5_bss->BSSID));
			goto end;
		}

		/* Only for 2G backhaul */
		if (WBD_BAND_TYPE_LAN_2G(i5_ifr->band)) {
			/* Only if the RSSI is stronger than threshold and if it is not
			 * informed already
			 */
			if ((sta->stats.rssi > info->t_2g_bs_bsta_rssi) &&
				!WBD_ASSOC_ITEM_IS_BH_OPT(sta->flags)) {
				WBD_INFO("%s Send assoc STA["MACDBG"] metrics RSSI[%d > %d]\n",
					i5_ifr->ifname, MAC2STRDBG(i5_sta->mac),
					sta->stats.rssi, info->t_2g_bs_bsta_rssi);
				ret = ieee1905_send_assoc_sta_link_metric(
					i5_controller_device, i5_sta);
				if (ret == 0) {
					sta->flags |= WBD_FLAGS_ASSOC_ITEM_BH_OPT;
				}
			}
		}
	}

end:
	WBD_EXIT();
	return;
}

/* Bakchual STA weak client watch dog timer callback */
static void
wbd_slave_backhaul_sta_weak_client_watchdog_timer_cb(bcm_usched_handle *hdl, void *arg)
{
	int ret = WBDE_OK, is_processed = 0;
	wbd_info_t *info = (wbd_info_t*)arg;
	i5_dm_device_type *i5_self_device;
	i5_dm_interface_type *i5_iter_ifr;
	i5_dm_bss_type *i5_iter_bss;
	i5_dm_clients_type *i5_iter_sta;
	wbd_assoc_sta_item_t* sta;
	WBD_ENTER();

	WBD_DEBUG("Backhaul sta weak client watchdog timer\n");

	i5_self_device = i5DmGetSelfDevice();

	/* Validate arg */
	WBD_ASSERT_ARG(info, WBDE_INV_ARG);
	WBD_ASSERT_ARG(i5_self_device, WBDE_INV_ARG);

	/* For each backhaul STA */
	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_device->interface_list) {

		if (!i5_iter_ifr->isConfigured) {
			continue;
		}

		foreach_i5glist_item(i5_iter_bss, i5_dm_bss_type, i5_iter_ifr->bss_list) {

			/* Only check in backhaul BSS */
			if (!(i5_iter_bss->mapFlags & IEEE1905_MAP_FLAG_BACKHAUL)) {
				continue;
			}

			foreach_i5glist_item(i5_iter_sta, i5_dm_clients_type,
				i5_iter_bss->client_list) {

				sta = (wbd_assoc_sta_item_t*)i5_iter_sta->vndr_data;
				if (!sta) {
					continue;
				}

				if (!I5_CLIENT_IS_BSTA(i5_iter_sta)) {
					WBD_INFO("BSS["MACDBG"] STA["MACDBG"] is Not Backhaul "
						"STA\n", MAC2STRDBG(i5_iter_bss->BSSID),
						MAC2STRDBG(i5_iter_sta->mac));
					continue;
				}

				/* If the STA needs to be ignored. Dont process */
				if (sta->status == WBD_STA_STATUS_IGNORE) {
					WBD_INFO("BSS["MACDBG"] STA["MACDBG"] Ignored\n",
						MAC2STRDBG(i5_iter_bss->BSSID),
						MAC2STRDBG(i5_iter_sta->mac));
					continue;
				}

				/* Update processed flag. If none of the backhaul STAs are processed
				 * no need of watchdog timer as there are no STAs or all the STAs
				 * needs to be ignored
				 */
				is_processed = 1;

				/* Skip the bouncing STA */
				if (sta->error_code == WBDE_DS_BOUNCING_STA) {
					time_t now = time(NULL);
					time_t gap;

					gap = now - sta->dwell_start;
					/* Check if the STA still in dwell state */
					if (sta->dwell_time > gap) {
						WBD_INFO("Still in dwell state. BSS["MACDBG"] "
							"BHSTA["MACDBG"] error_code[%d] dwell[%lld]"
							" dwell_start[%lld] gap[%lld]\n",
							MAC2STRDBG(i5_iter_bss->BSSID),
							MAC2STRDBG(i5_iter_sta->mac),
							sta->error_code,
							(long long)sta->dwell_time,
							(long long)sta->dwell_start,
							(long long)gap);
						continue;
					}
					/* Dwell state is expired. so, remove the dwell state */
					sta->error_code = WBDE_OK;
					sta->dwell_start = 0;
					sta->dwell_time = 0;
				}

				/* Update the stats for this backhaul STA */
				wbd_slave_get_backhaul_assoc_sta_metric(i5_iter_bss->ifname,
					i5_iter_sta);
				wbd_slave_check_backhaul_weak_sta(info, i5_iter_sta);
			}
		}
	}

	if (!is_processed) {
		WBD_INFO("Backhaul STA weak client watchdog timer can be removed\n");
		wbd_slave_remove_backhaul_sta_weak_client_watchdog_timer(info);
	}

end:
	WBD_EXIT();
}

/* Create the bakchual STA weak client watch dog timer */
void
wbd_slave_create_backhaul_sta_weak_client_watchdog_timer(wbd_info_t *info)
{
	int ret = WBDE_OK;
	WBD_ENTER();

	if (info->wbd_slave->flags & WBD_BKT_SLV_FLAGS_BH_WD_WEAK_CLIENT) {
		WBD_INFO("Backhaul STA weak client watchdog timer already created\n");
		goto end;
	}

	ret = wbd_add_timers(info->hdl, info, WBD_SEC_MICROSEC(info->max.tm_wd_bh_weakclient),
		wbd_slave_backhaul_sta_weak_client_watchdog_timer_cb, 1);
	if (ret != WBDE_OK) {
		WBD_WARNING("Interval[%d] Failed to create backhaul STA weak client "
			"watchdog timer\n", info->max.tm_wd_bh_weakclient);
		goto end;
	}

	info->wbd_slave->flags |= WBD_BKT_SLV_FLAGS_BH_WD_WEAK_CLIENT;
end:
	WBD_EXIT();
}

/* Remove the bakchual STA weak client watch dog timer */
static void
wbd_slave_remove_backhaul_sta_weak_client_watchdog_timer(wbd_info_t *info)
{
	WBD_ENTER();
	if (info->wbd_slave->flags & WBD_BKT_SLV_FLAGS_BH_WD_WEAK_CLIENT) {
		WBD_INFO("Backhaul STA weak client watchdog timer exists. Remove it\n");
		wbd_remove_timers(info->hdl, wbd_slave_backhaul_sta_weak_client_watchdog_timer_cb,
			info);
		info->wbd_slave->flags &= ~WBD_BKT_SLV_FLAGS_BH_WD_WEAK_CLIENT;
	}
	WBD_EXIT();
}

/* Get score of a backhaul STA */
static uint32
wbd_slave_get_bsta_score(i5_dm_interface_type *i5_ifr, wbd_best_bsta_ident_info_t *bsta_info)
{
	int rssi = 0, n_rssi = 0, n_stored_bssid = 0, n_band = 0;
	uint32 node_score = 0;
	char *strbssid = NULL;
	WBD_ENTER();

	/* If RSSI is weaker than 75, then take the full RSSI value as score and do not
	 * consider any other parameters. This makes sure to select the backhaul STA with
	 * better RSSI
	 */
	blanket_get_rssi(i5_ifr->ifname, NULL, &rssi);
	if (rssi < WBD_SLAVE_BH_STA_SELECT_THLD) {
		n_rssi = 100 + rssi;
		if (n_rssi < 0) {
			n_rssi = 0;
		}
		goto scoring;
	} else {
		n_rssi = 100;
	}

	/* If the BSSID is stored for this backhaul STA, then give full score */
	strbssid = blanket_nvram_prefix_safe_get(i5_ifr->prefix, NVRAM_BSSID);
	if (strbssid && (strlen(strbssid) >= WBD_STR_MAC_LEN)) {
		n_stored_bssid = 100;
	}

	/* Give score based on band. Give preference based in the order 6G, 5G and least 2G */
	if (i5_ifr->band & BAND_2G) {
		n_band = 25;
	} else if (i5_ifr->band & (BAND_5GL | BAND_5GH)) {
		n_band = 50;
	} else {
		n_band = 100;
	}

scoring:
	/* Calculate the score for the node */
	node_score = n_rssi + n_stored_bssid + n_band;

	/* For cert tests avoid selecting bss which got removed as part of bsta mld reconfig */
	if (I5_IS_MAP_CERT(((i5_config_type *)ieee1905_get_i5_config())->flags)) {
		int is_map_link_removed = atoi(blanket_nvram_prefix_safe_get(i5_ifr->prefix,
			NVRAM_MAP_LINK_REMOVED));
		if (is_map_link_removed) {
			node_score = 10;
		}
	}

	WBD_INFO("For %s:BSTA["MACDBG"] : rssi=%d, rssi_thld=%d, n_rssi=%d, BSSID=%s, "
		"n_stored_bssid=%d, band=%d, n_band=%d, score=%d\n",
		i5_ifr->ifname, MAC2STRDBG(i5_ifr->InterfaceId), rssi, WBD_SLAVE_BH_STA_SELECT_THLD,
		n_rssi, strbssid ? strbssid : "NULL", n_stored_bssid, i5_ifr->band, n_band,
		node_score);

	WBD_EXIT();

	return node_score;
}

/* If multiple backhaul STA's connected, then choose the best one */
i5_dm_interface_type*
wbd_slave_choose_best_bh_sta()
{
	int ret = WBDE_OK;
	uint32 best_score = 0, node_score;
	i5_dm_device_type *i5_self_dev = NULL;
	i5_dm_interface_type *i5_iter_ifr = NULL, *best_ifr = NULL;
	wbd_best_bsta_ident_info_t *bsta_info;
	struct ether_addr bssid;

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_self_dev, &ret);

	bsta_info = &wbd_get_ginfo()->wbd_slave->best_bsta_info;

	/* Go through each interface */
	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {

		/* Only for STA interface */
		if (!I5_IS_BSS_STA(i5_iter_ifr->mapFlags)) {
			continue;
		}

		bzero(&bssid, sizeof(bssid));
		blanket_get_bssid(i5_iter_ifr->ifname, &bssid);
		if (ETHER_ISNULLADDR(&bssid)) {
			WBD_INFO("%s not associated\n", i5_iter_ifr->ifname);
			continue;
		}

		blanket_get_peer_mld_mac(i5_iter_ifr->ifname, &bssid,
			(struct ether_addr*)i5_iter_ifr->bsta_peer_mld);

		/* if the BSSID and STA MAC matches with the last backhaul STEER request then choose
		 * that STA
		 */
		if ((eacmp(bsta_info->bh_steer_sta, i5_iter_ifr->InterfaceId) == 0) &&
			((eacmp(bsta_info->bh_steer_bssid, i5_iter_ifr->bssid) == 0) ||
			(eacmp(bsta_info->bh_steer_bssid, i5_iter_ifr->bsta_peer_mld) == 0))) {
			best_ifr = i5_iter_ifr;
			WBD_INFO("Selecting %s STA MAC["MACDBG"] as best bSTA as Steer "
				"BSSID["MACDBG"] matches with BSSID["MACF"] or Peer MLD["MACF"]\n",
				i5_iter_ifr->ifname, MAC2STRDBG(bsta_info->bh_steer_sta),
				MAC2STRDBG(bsta_info->bh_steer_bssid),
				ETHERP_TO_MACF(i5_iter_ifr->bssid),
				ETHERP_TO_MACF(i5_iter_ifr->bsta_peer_mld));
			goto end;
		}

		node_score = wbd_slave_get_bsta_score(i5_iter_ifr, bsta_info);
		if (node_score > best_score) {
			best_score = node_score;
			best_ifr = i5_iter_ifr;
		} else if (best_ifr && node_score && (best_score == node_score) &&
			(i5_iter_ifr->band > best_ifr->band)) {
			WBD_INFO("Now selecting %s as %x is higher than %x\n", i5_iter_ifr->ifname,
				i5_iter_ifr->band, best_ifr->band);
			best_ifr = i5_iter_ifr;
		}
	}

end:
	WBD_INFO("best BSTA is %s\n", best_ifr ? best_ifr->ifname : "None");
	return best_ifr;
}

/* Callback to set txpwr */
static void
wbd_slave_set_txpwr_cb(bcm_usched_handle *hdl, void *arg)
{
	int ret = WBDE_OK;
	wbd_txpwr_arg_t *txpwr_arg = NULL;
	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(arg, WBDE_INV_ARG);

	txpwr_arg = (wbd_txpwr_arg_t *)arg;
	WBD_ERROR("ifname: %s Setting tx pwr limit: txpwr [%dqdBm]\n",
		txpwr_arg->ifname, txpwr_arg->txpwr);
	blanket_set_txpwr(txpwr_arg->ifname, txpwr_arg->txpwr);
end:
	if (txpwr_arg) {
		free(txpwr_arg);
	}
	WBD_EXIT();
	return;
}

/* Customers may not use wlconf where we set mldx_ifnames or some customers may just set
 * wlx_mld_unit. From wbd_slave we set both mldx_ifnames and wlx_mld_unit. So, Here making sure that
 * both are set for primary. This usually applicable after restoredefault
 */
void
wbd_slave_validate_mld_config_on_primary()
{
	int ret = WBDE_OK, nv_mld_unit;
	i5_dm_device_type *i5_self_dev = NULL;
	i5_dm_interface_type *i5_iter_ifr = NULL;
	char *mld0_ifnames, *entry;
	bool is_set = FALSE;
	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_self_dev, &ret);

	mld0_ifnames = blanket_nvram_safe_get("mld0_ifnames");

	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {

		int mlo_enable = 0;

		/* Skip non wireless interfaces */
		if (!I5_IS_IFR_WIRELESS(i5_iter_ifr->flags)) {
			continue;
		}

		nv_mld_unit = blanket_get_config_val_int(i5_iter_ifr->prefix, NVRAM_MLD_UNIT,
			I5_INVALID_MLD_UNIT);
		entry = find_in_list(mld0_ifnames, i5_iter_ifr->ifname);

		(void)blanket_iovar_getint(i5_iter_ifr->ifname, "mlo_enable", &mlo_enable);
		/* If MLO disabled, then unset the mld_unit and remove ifname from mld0_ifnames */
		if (!mlo_enable) {
			/* If ifname is present in mld0_ifnames, remove ifname from it */
			if (entry) {
				wbd_slave_remove_ifname_from_list(i5_iter_ifr->ifname,
					"mld0_ifnames");
				is_set = TRUE;
			}
			/* If wlx_mld_unit is 0 then unset it */
			if (nv_mld_unit == 0) {
				WBD_INFO("nvram unset %s%s\n", i5_iter_ifr->prefix, NVRAM_MLD_UNIT);
				blanket_nvram_prefix_unset(i5_iter_ifr->prefix, NVRAM_MLD_UNIT);
				is_set = TRUE;
			}
			continue;
		}

		/* If ifname is present in mld0_ifnames and wlx_mld_unit is not 0, set it */
		if (entry && (nv_mld_unit != 0)) {
			WBD_INFO("nvram set %s%s=0\n", i5_iter_ifr->prefix, NVRAM_MLD_UNIT);
			blanket_nvram_prefix_set(i5_iter_ifr->prefix, NVRAM_MLD_UNIT, "0");
			is_set = TRUE;
		}
		/* If wlx_mld_unit is 0 and ifname is not present in mld0_ifnames, add it. */
		if ((nv_mld_unit == 0) && !entry) {
			wbd_slave_add_ifname_to_list(i5_iter_ifr->ifname, "mld0_ifnames");
			is_set = TRUE;
		}
	}
end:
	if (is_set) {
		nvram_commit();
	}
	WBD_EXIT();
	return;
}

/* Helper function to set bss mld_unit */
static int
wbd_slave_set_bss_mldunit(char* ifname, int mld_unit)
{
	int ret = WBDE_OK;
	int bssidx, unit, subunit;
	int cur_mld_unit;
	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(ifname, WBDE_INV_ARG);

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

	ret = blanket_iovar_getint(ifname, "mld_unit", &cur_mld_unit);
	if ((ret == WBDE_OK) && (cur_mld_unit != mld_unit)) {
		int retry_count = 10;

		WBD_INFO("ifname[%s] update mld unit from exiting value[%d] to new value[%d]\n",
			ifname, cur_mld_unit, mld_unit);
		ret = blanket_bss_disable(ifname, bssidx);
		/* In the mld, bss down iovar, when issued on the aux link, it forwards to the main
		 * and returns. Main link then sends the bss down to all peers in the mld,
		 * which takes a few milliseconds. In case the mld_unit iovar fails due to bss not
		 * being down, retry 3 times, waiting 5 ms after each attempt.
		 */
		while ((ret = blanket_iovar_setint(ifname, "mld_unit", mld_unit)) && retry_count) {
			usleep(WBD_SLEEP_MLO_BSSDOWN_WAIT * 1000);
			retry_count--;
		}

		if (ret != WBDE_OK) {
			WBD_ERROR("ifname[%s] failed to update mld unit to value[%d]\n",
				ifname, mld_unit);
		}

		ret = blanket_bss_enable(ifname, bssidx);
	}
end:
	return ret;
}

/* Helper function to set bss mldunit and mld_nlinks */
static void
wbd_slave_set_bss_mldunit_mldnlinks(uint8 *mld_nlinks, i5_dm_bss_type *i5_bss)
{
	int ret = WBDE_OK;
	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(i5_bss, WBDE_INV_ARG);
	WBD_ASSERT_ARG(mld_nlinks, WBDE_INV_ARG);

	WBD_INFO("Setting BSS [%s] mld_unit[%d] mld_nlinks[%d]\n",
		i5_bss->ifname, i5_bss->mld_unit, mld_nlinks[i5_bss->mld_unit]);

	/* Set mld unit IOVAR */
	wbd_slave_set_bss_mldunit(i5_bss->ifname, i5_bss->mld_unit);
	/* Set mld_nlinks for the BSS */
	blanket_iovar_setint(i5_bss->ifname, "mld_nlinks", mld_nlinks[i5_bss->mld_unit]);

end:
	WBD_EXIT();
}

/* Helper function to reconfig bss setting of mld_nlinks and mld_unit */
int
wbd_slave_reconfig_bss_mldunit_mldnlinks(wbd_info_t *info)
{
	int ret = WBDE_OK;
	i5_dm_device_type *i5_device;
	i5_dm_interface_type *iter_ifr = NULL;
	i5_dm_interface_type *i5_ifr_main = NULL;
	i5_dm_bss_type *i5_bss = NULL;
	i5_frcd_inact_main_t *frcd_inact_main = NULL;

	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_device, &ret);

	/* Main interface to update mld_nlinks and mld_unit by doing bsscfg down/up */
	i5_ifr_main = i5DmFindMainMLOLinkInterface();
	if (i5_ifr_main != NULL) {
		/* Traverse each forced inactive list */
		foreach_iglist_item(frcd_inact_main, i5_frcd_inact_main_t,
			i5_dm_network_topology.frcd_inact_main) {

			if (!frcd_inact_main->inact_bss) {
				continue;
			}

			wbd_slave_set_bss_mldunit_mldnlinks(i5_device->mld_nlinks,
				frcd_inact_main->inact_bss);
		}

		/* Traverse each interfce bss list */
		foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr_main->bss_list) {
			if (!I5_IS_MLD_UNIT_VALID(i5_bss->mld_unit)) {
				continue;
			}
			wbd_slave_set_bss_mldunit_mldnlinks(i5_device->mld_nlinks,
				i5_bss);
		}
	}

	/* AUX interface to update mld_nlinks and mld_unit by doing bsscfg down/up */
	foreach_i5glist_item(iter_ifr, i5_dm_interface_type, i5_device->interface_list) {
		if (!I5_IS_IFR_WIRELESS(iter_ifr->flags)) {
			continue;
		}
		if (I5_IFR_IS_MAIN_LINK(iter_ifr)) {
			continue;
		}
		foreach_i5glist_item(i5_bss, i5_dm_bss_type, iter_ifr->bss_list) {
			if (!I5_IS_MLD_UNIT_VALID(i5_bss->mld_unit)) {
				continue;
			}
			wbd_slave_set_bss_mldunit_mldnlinks(i5_device->mld_nlinks,
				i5_bss);
		}
	}

	/* Enable ALL BSS for Reconfiguring the MLD Links */
	wbd_blanket_util_enable_disable_all_bss(1,
		(IEEE1905_MAP_FLAG_FRONTHAUL | IEEE1905_MAP_FLAG_BACKHAUL));

end:
	WBD_EXIT();
	return ret;
}

/* Updates ssid advertisement for the bss.
 * Returns 1 if changed, 0 if not changed.
 */
static int
wbd_slave_update_ssid_advertisement(char *ifname, char *prefix, int value)
{
	int ret;
	char cmd[WBD_MAX_BUF_256] = {0};

	WBD_ENTER();

	ret = blanket_nvram_prefix_match_set_int(prefix, NVRAM_CLOSED, value, 0);
	if (ret == 0) {
		goto end;
	}

	blanket_set_closed(ifname, value);
	snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set ignore_broadcast_ssid \"%d\"",
		ifname, value);
	WBD_INFO("%s\n", cmd);
	system(cmd);

end:
	WBD_EXIT();
	return ret;
}

/* Function to handle hapd mld_unit change without restart */
static void
wbd_slave_update_hapd_mldunit(i5_dm_bss_type *i5_bss)
{
	char cmd[WBD_MAX_BUF_512] = {0};
	int ret = BCME_OK;

	/* Validate arg */
	WBD_ASSERT_ARG(i5_bss, WBDE_INV_ARG);

	snprintf(cmd, sizeof(cmd), "hostapd_cli -i %s set mld_unit %d", i5_bss->ifname,
		i5_bss->mld_unit);
	WBD_INFO("%s\n", cmd);
	system(cmd);

end:
	return;
}

/*
 * Updates existing bss configurations of agent device based on the data received in advance bss
 * reconfiguration request message from the controller.
 */
int
wbd_slave_update_bss_configurations(i5_rsn_params_obj_t *rsn_params)
{
	i5_bss_security_obj_t *bss_security_obj;
	ieee1905_client_bssinfo_type bssinfo;
	i5_dm_interface_type *pdmif;
	i5_dm_bss_type *pbss;
	i5_dm_device_type *self_dev = NULL;
	char prefix[IFNAMSIZ + 2] = {0};
	int ret = WBDE_OK;

	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_DEVICE(self_dev, &ret);

	// Find the interface corresponding to the RUID.
	pdmif = wbd_ds_get_i5_ifr_in_device(self_dev, rsn_params->RUID, &ret);
	if (!pdmif) {
		WBD_ERROR("In Device["MACDBG"] could not find interface corresponding to "
			"RUID["MACDBG"] \n", MAC2STRDBG(self_dev->DeviceId),
			MAC2STRDBG(rsn_params->RUID));
		goto end;
	}

	foreach_iglist_item(bss_security_obj, i5_bss_security_obj_t,
		rsn_params->bss_security_objs) {
		/* Find the BSS based on BSSID(If not NULL) or BSS index(If BSSID is NULL) */
		if (ETHER_ISNULLADDR(bss_security_obj->BSSID)) {
			if (bss_security_obj->bssidx == -1) {
				WBD_ERROR("BSSIDX is -1 for IFR["MACF"]\n",
					ETHERP_TO_MACF(pdmif->InterfaceId));
				continue;
			}
			pbss = i5DmFindBSSFromInterfaceForBSSIdx(pdmif, bss_security_obj->bssidx);
		} else {
			pbss = wbd_ds_get_i5_bss_in_ifr(pdmif, bss_security_obj->BSSID, &ret);
		}
		if (!pbss) {
			WBD_ERROR("In Device["MACDBG"] IFR["MACDBG"] could not find bss "
				"corresponding to BSSID["MACDBG"] or BSSIDX[%d] hence skip "
				"processing.\n",
				MAC2STRDBG(self_dev->DeviceId), MAC2STRDBG(pdmif->InterfaceId),
				MAC2STRDBG(bss_security_obj->BSSID), bss_security_obj->bssidx);
			continue;
		}

		bzero(&bssinfo, sizeof(bssinfo));
		snprintf(prefix, sizeof(prefix), "%s_", pbss->ifname);
		if (I5_IS_RSN_PARAM_CONFIG_PRESENT(rsn_params->flags)) {
			if (i5WlCfgDecodeSecurityIe(bss_security_obj->security_ie,
				bss_security_obj->security_ie_len, &bssinfo) != 0) {
				WBD_ERROR("Failed to decode security ie for bss["MACDBG"].\n",
					MAC2STRDBG(pbss->BSSID));
				prhex("Security Ie:", bss_security_obj->security_ie,
					bss_security_obj->security_ie_len);
				continue;
			}

			if (!bssinfo.AuthType) {
				bssinfo.AuthType = IEEE1905_AUTH_OPEN;
			}

			// Update bssinfo band and map flags from bss pointer for validation.
			bssinfo.band_flag = pdmif->band;
			bssinfo.map_flag = pbss->mapFlags;
			if (ieee1905_is_bssinfo_valid(&bssinfo)) {
				WBD_ERROR("Bssinfo validation failed for BSSID["MACDBG"] "
					"band_flag[0x%x] auth[0x%x] encr[0x%x] "
					"SecurityIe_Auth_Flag[0x%x] RsnCaps[0x%x] "
					"owe_trans_bss[%s]\n", MAC2STRDBG(pbss->BSSID),
					bssinfo.band_flag, bssinfo.AuthType,
					bssinfo.EncryptType, bssinfo.SecurityIe_Auth_Flag,
					bssinfo.RsnCaps, bssinfo.owe_transition_bss_name);
				continue;
			}

			WBD_INFO("RsnObj_flags[0x%x] updating ifname[%s] prefix[%s] "
				"BSSID["MACDBG"] band_flag[0x%x] with auth[0x%x] encr[0x%x] "
				"flag[0x%x] SecurityIe_Auth_Flag[0x%x] RsnCaps[0x%x] RSNXE[0x%x] "
				"owe_trans_bss[%s].\n", rsn_params->flags, pbss->ifname, prefix,
				MAC2STRDBG(pbss->BSSID), bssinfo.band_flag, bssinfo.AuthType,
				bssinfo.EncryptType, bssinfo.flags, bssinfo.SecurityIe_Auth_Flag,
				bssinfo.RsnCaps, bssinfo.rsnxe, bssinfo.owe_transition_bss_name);
			(void)wbd_slave_update_security_settings(pbss->ifname, prefix, &bssinfo,
				pbss);
		}

		if (I5_IS_BSS_ADV_CONFIG_PRESENT(rsn_params->flags)) {
			unsigned char adv_config_flag = bss_security_obj->adv_config_flag;

			bssinfo.Closed = !I5_IS_BSS_SSID_ADVERTISEMENT_ENABLED(adv_config_flag);
			WBD_INFO("RsnObj_flags[0x%x] updating ifname[%s] prefix[%s] "
				"BSSID["MACDBG"] SSID_Advertisement[%d]\n", rsn_params->flags,
				pbss->ifname, prefix, MAC2STRDBG(pbss->BSSID), !bssinfo.Closed);
			if (wbd_slave_update_ssid_advertisement(pbss->ifname, prefix,
				bssinfo.Closed)) {
				nvram_commit();
			}
		}
	}
	/* Hostapd reload needs to be done after the configurations are updated. This will be done
	 * from IEEE1905 using notify_command callback once all the BSS configurations are updated.
	 */

end:
	WBD_EXIT();

	return ret;
}
