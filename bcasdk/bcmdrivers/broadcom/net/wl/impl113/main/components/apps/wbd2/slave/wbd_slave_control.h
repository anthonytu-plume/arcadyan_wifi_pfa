/*
 * WBD Weak Client identification Policy declarations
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
 * $Id: wbd_slave_control.h 618311 2016-02-10 15:06:06Z $
 */

#ifndef _WBD_SLAVE_CONTROL_H_
#define _WBD_SLAVE_CONTROL_H_

#include "ieee1905.h"
#include "wbd.h"
#include "wbd_shared.h"
#include "wbd_ds.h"
#include "ieee1905_wlcfg.h"

/* Structure to hold params to check if the backhaul steered to target bssid */
typedef struct wbd_bh_steer_check_arg {
	ieee1905_backhaul_steer_msg *bh_steer_msg;
	char ifname[IFNAMSIZ];
	char prefix[IFNAMSIZ];
	int check_cnt;
	bool is_ifr_changed;
	/* Real, physical BSSID resolved for bh_steer_msg->opclass/channel; all-zero if
	 * resolution wasn't needed, in which case bh_steer_msg->trgt_bssid is used as-is.
	 */
	unsigned char real_link_bssid[MAC_ADDR_LEN];
} wbd_bh_steer_check_arg_t;

/* Flags to be used in wbd_slave_steer_resp_cb_data_t structure */
#define WBD_STEER_RESP_CB_FLAGS_RETRY	0x01	/* Steer retry is happening */

/* Structure to be sent back to slave from steering library upon processing the BTM response */
typedef struct wbd_slave_steer_resp_cb_data {
	uint8 flags;				/* Flags of type WBD_STEER_RESP_CB_FLAGS_XXX */
	unsigned short request_flags;		/* IEEE1905_STEER_FLAGS_XXX values */
	struct ether_addr req_al_mac;		/* ALMAC from where the STEER request came */
	wl_wlif_bss_trans_data_t ioctl_data;	/* Steering request data */
	wl_wlif_wnm_btq_nbr_list_t nbr_list;	/* Preferred target bss wnm neighbor list */
} wbd_slave_steer_resp_cb_data_t;

/* Enum for RSN modes */
typedef enum {
	WBD_RSN_MODE_RSNE = 0,	/* RSNE Mode */
	WBD_RSN_MODE_RSNO = 1,	/* RSNE Override Mode */
	WBD_RSN_MODE_RSNOP = 2	/* RSNE Override2 Mode */
} wbd_rsn_mode_t;

/* Callback from IEEE 1905 module when the agent gets STEER request */
extern void wbd_slave_process_map_steer_request_cb(wbd_info_t *info, ieee1905_steer_req *steer_req);

/* Callback from IEEE 1905 module when the agent gets block/unblock STA request */
extern void wbd_slave_process_map_block_unblock_sta_request_cb(wbd_info_t *info,
	ieee1905_block_unblock_sta *block_unblock_sta);

/* Callback from IEEE 1905 module for channel preference report */
void wbd_slave_prepare_local_channel_preference(i5_dm_interface_type *i5_intf,
	ieee1905_chan_pref_rc_map_array *cp);

/* Callback from IEEE 1905 module when the agent gets Channel Selection request */
extern void wbd_slave_process_chan_selection_request_cb(wbd_info_t *info,
	i5_dm_device_type *i5_device, i5_dm_interface_type *pdmif,
	ieee1905_chan_pref_rc_map_array *cp, unsigned char rclass_local_count,
	ieee1905_chan_pref_rc_map *local_chan_pref);

/* Callback from IEEE 1905 module when the agent gets set tx power limit */
extern void wbd_slave_process_set_tx_power_limit_cb(wbd_info_t *info,
	char *ifname, unsigned char tx_power_limit);

/* Callback from IEEE 1905 module to get the backhual link metric */
int wbd_slave_process_get_backhaul_link_metric_cb(wbd_info_t *info, char *ifname,
	unsigned char *interface_mac, ieee1905_backhaul_link_metric *metric);

/* This creates the BSS on the interface */
int wbd_slave_create_bss_on_ifr(wbd_info_t *info, char *ifname,
	ieee1905_glist_t *bssinfo_list, ieee1905_policy_config *policy, unsigned char policy_type);

/* Reconfigure AP MLD configuration. This gets called when agent receives AP MLD Configuration
 * Request message from controller
 */
void wbd_slave_reconfigure_ap_mld();

/* Reconfigure bSTA MLD configuration. This gets called when agent receives bSTA MLD Configuration
 * Request message from controller
 */
void wbd_slave_reconfigure_bsta_mld();

/* Callback from IEEE 1905 module to steer backhaul to a different bss */
void wbd_slave_process_bh_steer_request_cb(bcm_usched_handle *hdl, void *arg);

/* Add SSID in SSID to MLD Unit mapping table */
wbd_slave_ssid_mldunit_map_t *wbd_slave_add_ssid_in_ssid_mldunit_map(ieee1905_ssid_type *ssid,
	int8 mld_unit);

/* Passes the association control request to the ieee1905 */
extern void wbd_slave_send_assoc_control(int blk_time, unsigned char *source_bssid,
	unsigned char *trgt_bssid, struct ether_addr *sta_mac);

/* Create the bakchual STA weak client watch dog timer */
extern void wbd_slave_create_backhaul_sta_weak_client_watchdog_timer(wbd_info_t *info);

/* Move ifname from NVRAM "nvname_from" to NVRAM "nvname_to" */
int wbd_slave_move_ifname_to_list(char *ifname, char *nvname_from, char *nvname_to);

/* If multiple backhaul STA's connected, then choose the best one */
i5_dm_interface_type* wbd_slave_choose_best_bh_sta();

/* Process Non-operable Chspec Update of an IFR, & Send Consolidated Exclude list to ACSD */
extern int wbd_slave_process_nonoperable_channel_update(i5_dm_interface_type *in_ifr);

/* Update akm when fbt is enabled */
void wbd_slave_update_akm_with_fbt();

/* Issue all Multi-AP iovar to firmware for all the BSS on a interface */
void wbd_slave_apply_map_iovars_on_ifr(i5_dm_interface_type *i5_ifr);

/* Issue all Multi-AP iovar to firmware */
void wbd_slave_apply_map_iovars(void);

/* Apply FBT iovars */
void wbd_slave_apply_fbt_iovars();

/* Calculate all MLD link counts using systematic two-phase approach */
void wbd_slave_calculate_all_mld_nlinks(uint8 *mld_nlinks);

/* Helper Fn to add new bss at run time to hostapd for the given interface */
int wbd_slave_add_new_bss_to_hostapd_for_intf(i5_dm_interface_type *i5_ifr, uint8 *mld_nlinks,
	int *is_added, int8 target_mld_unit);

/* Function to process DD TCP server Rx packets */
void wbd_slave_process_dpp_tcp_server_rx(bcm_usched_handle *handle, void *arg,
	bcm_usched_fds_entry_t *entry);

/* Function to find the bridge name from lanX_ifnames */
char *wbd_slave_find_bss_bridge_from_lan_ifnames(char *ifname);

/* Customers may not use wlconf where we set mldx_ifnames or some customers may just set
 * wlx_mld_unit. From wbd_slave we set both mldx_ifnames and wlx_mld_unit. So, Here making sure that
 * both are set for primary. This usually applicable after restoredefault
 */
void wbd_slave_validate_mld_config_on_primary();

/* Function to reconfig all the bss mld_unit and mld_nlinks */
int wbd_slave_reconfig_bss_mldunit_mldnlinks(wbd_info_t *info);

/* Function to update the bss configuration based on rsn parameters */
int wbd_slave_update_bss_configurations(i5_rsn_params_obj_t *rsn_params);

/* function to create control port for interface specific hostapd */
void wbd_slave_open_hapd_control_port(wbd_info_t *info);

/* Helper fn to reload hostapd after configuration changes */
void wbd_slave_update_bss_config_to_hostapd();

/* Apply all new configurations dynamically, without doing restart */
int wbd_slave_apply_all_new_config(wbd_info_t *info);

/* Erase the NVRAMs from the BSS */
int wbd_slave_erase_bss(char *vif_name, int bsscfg_idx, bool is_teardown,
	i5_dm_interface_type *i5_ifr);
#endif /* _WBD_SLAVE_CONTROL_H_ */
