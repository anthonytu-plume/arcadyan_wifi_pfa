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
 * $Id: wbd_blanket_utility.h 880789 2026-10-19 12:55:39Z $
 */

#ifndef _WBD_BLANKET_UTILITY_H_
#define _WBD_BLANKET_UTILITY_H_

#include "wbd.h"
#include <wlif_utils.h>

/* Get STA link metrics and STA traffic stats. ifname can be NULL. Use ifname from i5_bss */
int wbd_slave_process_get_assoc_sta_metric(char *ifname, unsigned char *bssid,
	i5_dm_clients_type *i5_sta, ieee1905_sta_link_metric *metric,
	ieee1905_sta_traffic_stats *traffic_stats, ieee1905_wifi6_sta_status *wifi6_sta_status,
	ieee1905_vendor_data *out_vndr_tlv);

/* Update BSS capability for all BSS in a interface */
void wbd_slave_update_bss_capability(i5_dm_interface_type *i5_ifr);

/** @brief STA has Associated or Disassociated on this device
 *
 * @param bssid		BSSID of the BSS on which STA  associated or disassociated
 * @param mac		MAC address of the STA
 * @param args		Structure holding extra function arguments
 * @return		IEEE1905 client structure
 */
i5_dm_clients_type *blanket_sta_assoc_disassoc(struct ether_addr *bssid, struct ether_addr *mac,
	i5_assoc_disassoc_fn_arg_t *args);

/** STA has assoc Failed connection
 * @param bssid		BSSID of the BSS on which STA has assoc failed
 * @param mac		MAC address of the STA
 * @param status	Failed connection association status code of tyep DOT11_SC_XXX
 * @param reason	Reason code of type DOT11_RC_XXX
 */
int
blanket_sta_assoc_failed_connection(struct ether_addr *bssid, struct ether_addr *mac, uint16 status,
	uint16 reason);

/** @brief Add All STA's Currently Associated with the BSS
 *
 * @param ifname	interface name of the BSS
 * @param bssid		BSSID of the BSS on which STA  associated
 * @param add_aff_stas	Whether to add affiliated STAs for MLO or not
 * @param i5_frcd_inact_main_alt_bss	Alternate BSS for the forced inactive main
 *
 * @return		status of the call. 0 Success. Non Zero Failure
 */
int blanket_add_all_associated_stas(char *ifname, struct ether_addr *bssid, bool add_aff_stas,
	i5_dm_bss_type *i5_frcd_inact_main_alt_bss);

/* Add all the associated STAs associated to the forced inactive main(Main AP not part of MLD) */
int blanket_add_all_associated_stas_from_forced_inactive_main(void);

/* Set AP_SCAN in WPA supplicant. Return TRUE if it is set else return FALSE */
int wbd_blanket_util_set_supplicant_ap_scan(i5_dm_interface_type *i5_ifr, int ap_scan);

/** @brief Check if a STA is in assoclist of the BSS or not. Add if present
 *
 * @param ifname	interface name of the BSS
 * @param bssid		BSSID of the BSS on which STA  associated
 * @param sta_mac	MAC address of the STA
 * @param out_i5_assoc_sta	Pointer to the newly added STA
 *
 * @return		status of the call. 0 Success. Non Zero Failure
 */
int blanket_check_and_add_sta_from_assoclist(char *ifname, struct ether_addr *bssid,
	struct ether_addr *sta_mac, i5_dm_clients_type **out_i5_assoc_sta);

/* Get Backhaul Associated STA metrics */
int wbd_slave_get_backhaul_assoc_sta_metric(char *ifname, i5_dm_clients_type *i5_sta);

/* Block or unblock backhaul STA assocaition. Incase of block, disassociate all backhaul STAs on
 * the self device
 */
extern void wbd_slave_block_unblock_backhaul_sta_assoc(int unblock);

/* Enable(BSS Up) or Disable(BSS Down) a given BSS
 * Incase of Disable, disassociate all the STAs associated to it
 */
extern void wbd_blanket_util_enable_disable_bss(i5_dm_bss_type *i5_bss, int enable, char *ifname);

/* Enable(BSS Up) or Disable(BSS Down) All BSS's with matching map_flags.
 * Incase of Disable, disassociate all the STAs associated to it
 */
extern void wbd_blanket_util_enable_disable_all_bss(int enable, uint16 map_flags);

/* We need to disable or enabled the roaming. If the i5_ifr is provided, it is for disable the
 * roaming, then disable in all the other STA interfaces except i5_ifr
 */
void wbd_ieee1905_set_bh_sta_params(t_i5_bh_sta_cmd cmd, i5_dm_interface_type *i5_ifr);

/* Get the interface metric like channel utilization and noise ect.. */
extern int wbd_blanket_get_interface_metric(char *ifname, ieee1905_interface_metric *metric);

/* Get backhaul STA profile of the connected device from sta_info. The ifanme can be WDS ifname
 * in case of upstream AP or backhaul STA interface name
 */
unsigned char wbd_blanket_get_bh_sta_profile(char *ifname);

/* set or unset association disallowed attribute in beacon */
int wbd_blanket_mbo_assoc_disallowed(char *ifname, unsigned char reason);

/* Set DFS channel clear, as indicated by the controller */
extern void wbd_blanket_set_dfs_chan_clear(char *ifname, ieee1905_chan_pref_rc_map *chan_pref);

/* Update the mapflags of all the wireless interfaces */
int wbd_slave_update_map_flags_of_all_ifr();

/* Check if any of the STA interface is connected to upstream AP */
i5_dm_interface_type* wbd_slave_is_other_bsta_associated(bool update_map_flags,
	bool get_bssid, i5_dm_interface_type *i5_ifr);

/* Set all backhaul STA credentials by extracting it from backhaul BSS.
 * This is helpful if the onboarding was over the Ethernet
 */
int
wbd_set_bh_sta_cred_from_bh_bss(wlif_bss_t *bss_in, ieee1905_client_bssinfo_type *bss);

/* Set roaming state. If RSSI based roaming, set roam trigger. state values allowed
 * 0 which is all roaming allowed(WLC_ROAM_STATE_ENABLED)
 * 1 Roaming disabled(WLC_ROAM_STATE_DISABLED)
 * 2 low RSSI roaming(WLC_ROAM_STATE_LOW_RSSI)
 */
void wbd_slave_set_bh_sta_roam_state(int state);

/* Disconnect all the backhaul STA interfaces except i5_ifr
 * also pass event interface to get assoc_link_bitmap
 */
void wbd_slave_disconnect_all_bstas(i5_dm_interface_type *evt_ifr, i5_dm_interface_type *i5_ifr);

/* Update BSSID's of all the backhaul STAs */
int wbd_blanket_util_update_bssids_of_all_bstas(i5_dm_device_type *i5_self_dev);

/* Disable roaming and keep the AP up on all the disconnected BSTAs */
void wbd_blanket_util_vap_up_on_disconnected_bstas(i5_dm_device_type *i5_self_dev);

/* Set keep_ap_up on all BSTAs */
void wbd_blanket_util_set_bsta_keep_ap_up(i5_dm_device_type *i5_self_dev, int keep_ap_up);

/* Check if the STA is associated or not */
int wbd_blanket_is_sta_associated(char *ifname);

/* Enable/Disable CCE advertisement in beacons and probe responses on all the fronthaul BSS in this
 * device
 */
void wbd_blanket_dpp_cce_indication(int enable);

/* Start/Stop DPP Chirping Procedure on all bSTAs */
int wbd_blanket_util_dpp_start_stop_chirp_on_bstas(bool start);

/* Start DPP Reconfiguration on all bSTAs */
int wbd_blanket_util_start_dpp_reconfig_on_bstas();

/* Performs backhaul STA steer on the agent device. real_link_bssid is the real,
 * physical BSSID for the link on bh_steer_req->opclass/channel -- unlike
 * trgt_bssid, which is the AP MLD address for MLO steering. NULL for non-MLO.
 */
void wbd_blanket_do_backhaul_sta_steer(char *prefix, char *ifname,
	ieee1905_backhaul_steer_msg *bh_steer_req, bool is_ifr_changed,
	i5_dm_interface_type *i5_ifr_main, unsigned char *real_link_bssid);

/* Check if MLO is enabled or not */
int wbd_slave_get_mlo_config();

/* Get affiliated AP metrics for a BSS */
int wbd_blanket_util_get_affiliated_ap_metrics(i5_dm_bss_type *i5_bss);

/* Read the VLAN(Traffic separation) configuration */
void wbd_slave_read_vlan_config(ieee1905_config *config);

/* Monitor the assoclist. If the client is present in firmware assoclist but not in datamodel,
 * add it. If the client is not present in firmware but present in datamodel, remove it
 */
void wbd_blanket_util_monitor_assoclist();

/* Run the hostapd or wpa_supplicant command and get the output */
int wbd_blanket_util_run_hapd_wpasupp_cmd(char *cmd, char *output, size_t output_sz);

/* Wrapper to wbd_create_wpa_hapd_control_handle with self-healing for MLO link IDs */
int wbd_blanket_util_create_wpa_hapd_control_handle(wbd_info_t *info, wbd_hapd_ctrl_t *hapd_ctrl,
	bcm_usched_fdscbfn *cbfn, i5_dm_bss_type *i5_bss);

/* Send a SET command to hostapd via control interface */
int wbd_blanket_util_hostapd_set_param(i5_dm_bss_type *i5_bss, const char *param_name,
	const char *param_value);
#endif /* _WBD_BLANKET_UTILITY_H_ */
