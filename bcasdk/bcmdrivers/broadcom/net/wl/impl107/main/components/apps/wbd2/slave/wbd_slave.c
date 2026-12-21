/*
 * WBD daemon (Linux)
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
 * $Id: wbd_slave.c 875995 2026-07-10 06:50:38Z $
 */

#include <getopt.h>

#include "wbd.h"
#include "wbd_tlv.h"
#include "wbd_shared.h"
#include "wbd_ds.h"
#include "wbd_com.h"
#include "wbd_json_utility.h"
#include "wbd_sock_utility.h"
#include "wbd_wl_utility.h"
#include "wbd_blanket_utility.h"
#include "wbd_plc_utility.h"
#include "wbd_slave_control.h"
#include "wbd_slave_com_hdlr.h"
#include "blanket.h"
#include <common_utils.h>
#include <wbd_qmd_shared.h>
#include <qosmap_utils.h>
#ifdef BCM_APPEVENTD
#include "wbd_appeventd.h"
#include "appeventd_wbd.h"
#endif /* BCM_APPEVENTD */
#include "wbd_slave_vndr_brcm.h"
#include "ieee1905.h"
#include <wlioctl.h>
#include <wlutils.h>

/* The following defines are copied from wlc_txbf.h */
#define TXBF_HE_SU_BFR_CAP      0x04
#define TXBF_HE_MU_BFR_CAP      0x08
#define TXBF_HE_SU_BFE_CAP      0x0004

/* wlc_pub.h */
#define WL_HE_FEATURES_DLOMU            0x0004	/**< HE DL-OFDMA MU */
#define WL_HE_FEATURES_ULOMU            0x0008

wbd_info_t *g_wbdinfo = NULL;
unsigned int wbd_msglevel = WBD_DEBUG_DEFAULT;
char g_wbd_process_name[BKT_MAX_PROCESS_NAME];

extern void RAND_bytes(unsigned char *buf, int num);
/* NIP response wait timer callback */
static void wbd_slave_nip_response_wait_timer_cb(bcm_usched_handle *hdl, void *arg);
/* Cretae a timer to START NIP with Controller/Other Agent */
static void wbd_slave_create_start_nip_timer(i5_dm_device_type *peer_device);
/* If it returns 0 start with WSC M1
 * else if it returns 1 start with NIP immediately
 * else if it returns 2 timer or hsreload will take care
 */
static int wbd_is_start_with_nip(wbd_info_t *info, i5_dm_device_type *ctrl_device,
	i5_dm_device_type *self_device);
static void wbd_slave_create_dpp_reconfig_watchdog_timer(wbd_info_t *info);

/* Read "wbd_ifnames" NVRAM and get actual ifnames */
extern int wbd_read_actual_ifnames(char *wbd_ifnames1, int len1, bool create);
/* Find First DWDS Primary Interface, with mode = STA */
extern int wbd_find_dwds_sta_primif(char *ifname, int len, char *ifname1, int len1);

/* Get Slave module info */
wbd_info_t *
wbd_get_ginfo()
{
	return (g_wbdinfo);
}

/* Gets Slave NVRAM settings */
static int
wbd_slave_retrieve_nvram_config(wbd_slave_item_t *slave)
{
	char *str, *prefix;
	int ret = WBDE_OK, num = 0;
	WBD_ENTER();

	prefix = slave->wbd_ifr.prefix;

	if (blanket_get_config_val_int(NULL, NVRAM_MAP_STA_WNM_CHECK, WBD_DEF_STA_WNM_CHECK)) {
		slave->parent->parent->flags |= WBD_INFO_FLAGS_STA_WNM_CHECK;
	}

	if (blanket_get_config_val_int(NULL, NVRAM_MAP_PER_CHAN_BCN_REQ,
		WBD_DEF_PER_CHAN_BCN_REQ)) {
		slave->parent->parent->flags |= WBD_INFO_FLAGS_PER_CHAN_BCN_REQ;
	}

	/* Read weak sta policy and steer flags nvram */
	str = blanket_nvram_prefix_safe_get(slave->wbd_ifr.primary_prefix, WBD_NVRAM_WEAK_STA_CFG);
	if (str[0] != '\0') {
		num = sscanf(str, "%d %d %d %u %d %x", &slave->weak_sta_policy.t_idle_rate,
			&slave->weak_sta_policy.t_rssi, &slave->weak_sta_policy.t_hysterisis,
			&slave->weak_sta_policy.t_tx_rate, &slave->weak_sta_policy.t_tx_failures,
			&slave->weak_sta_policy.flags);
	}
	if (num != 6) {
		/* In case of failure set default value */
		slave->weak_sta_policy.t_idle_rate = WBD_STA_METRICS_REPORTING_IDLE_RATE_THLD;
		slave->weak_sta_policy.t_rssi = WBD_STA_METRICS_REPORTING_RSSI_THLD;
		slave->weak_sta_policy.t_hysterisis =
			WBD_STA_METRICS_REPORTING_RSSI_HYSTERISIS_MARGIN;
		slave->weak_sta_policy.t_tx_rate = WBD_STA_METRICS_REPORTING_TX_RATE_THLD;
		slave->weak_sta_policy.t_tx_failures = WBD_STA_METRICS_REPORTING_TX_FAIL_THLD;
		slave->weak_sta_policy.flags = WBD_WEAK_STA_POLICY_FLAG_RSSI;
	}
	blanket_log_default_nvram("%s=%d %d %d %d %d %x\n", WBD_NVRAM_WEAK_STA_CFG,
		slave->weak_sta_policy.t_idle_rate, slave->weak_sta_policy.t_rssi,
		slave->weak_sta_policy.t_hysterisis, slave->weak_sta_policy.t_tx_rate,
		slave->weak_sta_policy.t_tx_failures, slave->weak_sta_policy.flags);

	slave->steer_flags = blanket_get_config_val_int(NULL,
		WLIFU_NVRAM_STEER_FLAGS, WLIFU_DEF_STEER_FLAGS);

	WBD_DEBUG("ifname[%s] prefix[%s] slave_flags[0x%X] BSSID_Info[0x%x] "
		"steer_flags[0x%x]\n",
		slave->wbd_ifr.ifr.ifr_name, prefix, slave->flags, slave->wbd_ifr.bssid_info,
		slave->steer_flags);

	WBD_EXIT();
	return ret;
}

/* Based on info mode & uplink connectivity, Slave decides type common to all Slaves on a device */
int
wbd_slave_identify_slave_type(wbd_info_t *info, wbd_slave_type_t *out_slave_type)
{
	int ret = WBDE_OK;
	char name[IFNAMSIZ] = {0}, name1[IFNAMSIZ] = {0};
	WBD_ENTER();

	/* Get the slave type */
	/* TODO : We just added only for ETHERNET, DWDS and PLC slaves. Needs to be
	 * done for MOCA interfaces
	 */

	/* Check if WBD Application Mode is Master */
	if (MAP_IS_CONTROLLER(info->map_mode)) {

		/* Slave Type is Master (PMSlave - Slave Running in Master) */
		*out_slave_type = WBD_SLAVE_TYPE_MASTER;
		goto end;
	}

	/* Find First DWDS Primary Interface, with mode = STA */
	ret = wbd_find_dwds_sta_primif(name, sizeof(name), name1, sizeof(name1));
	if (ret == WBDE_OK) {

		/* Slave Type is DWDS */
		*out_slave_type = WBD_SLAVE_TYPE_DWDS;
		goto end;
	}

#ifdef PLC_WBD
	/* Check if PLC is enabled */
	if (wbd_plc_is_enabled(&info->plc_info)) {

		/* Slave Type is PLC */
		*out_slave_type = WBD_SLAVE_TYPE_PLC;
		goto end;
	}
#endif /* PLC_WBD */

	/* Slave Type is Ethernet, By Default */
	*out_slave_type = WBD_SLAVE_TYPE_ETHERNET;

end:
	WBD_INFO("Slave Type[%d]\n", *out_slave_type);
	WBD_EXIT();
	return ret;
}

/* Update the non MAP BSS count on the vendor data section of IEEE1905's interface structure */
static void
wbd_slave_increment_nonmap_bss_count(char *ifname, char *prefix)
{
	int ret = WBDE_OK;
	unsigned char mapFlags;
	char primary_prefix[IFNAMSIZ] = {0};
	struct ether_addr radio_mac;
	i5_dm_interface_type *i5_ifr;
	WBD_ENTER();

	mapFlags = wbd_get_map_flags(prefix);
	/* Do not count STA interface as BSS */
	if (I5_IS_BSS_STA(mapFlags) ||
		(strcmp(blanket_nvram_prefix_safe_get(prefix, "mode"), "sta") == 0)) {
		WBD_DEBUG("ifname[%s] prefix[%s] mapFlags[0x%x] is STA\n",
		ifname, prefix, mapFlags);
		goto end;
	}

	/* skip BSS whose forced_inactive is set. This is the dummy BSS created on the main to be
	 * part of MLD where only aux BSS are present
	 */
	if (blanket_get_config_val_int(prefix, NVRAM_FORCED_INACTIVE, 0)) {
		WBD_INFO("ifname[%s] prefix[%s] %s is 1. Do not consider it\n",
			ifname, prefix, NVRAM_FORCED_INACTIVE);
		goto end;
	}

	/* get the primary prefix info */
	ret = blanket_get_radio_prefix(ifname, primary_prefix, sizeof(primary_prefix));
	WBD_ASSERT();

	/* Skip primary interface. This definitely get overwritten by first M2 */
	if (!strncmp(prefix, primary_prefix, sizeof(primary_prefix))) {
		WBD_INFO("ifname[%s] prefix[%s] Skip Primary interface\n", ifname, prefix);
		goto end;
	}

	/* Get the primary radio interface MAC address */
	blanket_get_radio_mac(primary_prefix, &radio_mac);

	i5_ifr = i5DmInterfaceFind(i5DmGetSelfDevice(), (unsigned char*)&radio_mac);
	if (i5_ifr == NULL) {
		WBD_INFO("IFR["MACF"] Not Found\n", ETHER_TO_MACF(radio_mac));
		goto end;
	}

	WBD_ASSERT_ARG(i5_ifr->vndr_data, WBDE_INV_ARG);

	((wbd_ifr_item_t*)i5_ifr->vndr_data)->non_map_bss_count++;
	WBD_INFO("ifname[%s] PrimaryPrifix[%s] RadioMAC["MACF"] non_map_bss_count[%d]\n",
		ifname, primary_prefix, ETHER_TO_MACF(radio_mac),
		((wbd_ifr_item_t*)i5_ifr->vndr_data)->non_map_bss_count);

end:
	WBD_EXIT();
}

#define BKT_SCAN_HOME_TIME_LT128 60 /* ms */

/* Fm driver, Fill Slave's Interface info to local ds */
static int
wbd_slave_fill_interface_info(wbd_info_t* info)
{
	int ret = WBDE_OK, in_band = WBD_BAND_LAN_2G;
	wbd_slave_item_t *slave = NULL;
	char wbd_ifnames[NVRAM_MAX_VALUE_LEN] = {0};
	char *ifnames_list = NULL, *non_map_ifnames = NULL;
	char name[IFNAMSIZ] = {0}, var_intf[IFNAMSIZ] = {0}, *next_intf, prefix[IFNAMSIZ];
	wbd_slave_type_t slave_type;
	char *appname = "wbd";
	wlc_rev_info_t rev = {0};
	char radio_ifname[IFNAMSIZ] = {0};
	int unit;
	i5_dm_device_type *self_device = i5DmGetSelfDevice();
	WBD_ENTER();

	/* Based on info mode & uplink connectivity, Slave decides type common to all Slaves */
	wbd_slave_identify_slave_type(info, &slave_type);

	/* Read "wbd_ifnames" NVRAM, get actual ifnames */
	wbd_read_actual_ifnames(wbd_ifnames, sizeof(wbd_ifnames), TRUE);

	/* read the non MAP ifnames to be retained as it is. This has the list of ifnames to be
	 * managed outside of smartmesh
	 */
	non_map_ifnames = blanket_nvram_safe_get(NVRAM_NON_MAP_IFNAMES);

	if ((ifnames_list = ieee1905_get_all_lanifnames_list()) == NULL) {
		WBD_ERROR("lanX_ifnames are empty\n");
		goto end;
	}
	WBD_INFO("Actual wbd_ifnames[%s] lan_ifnames[%s] List if ifnames managed outside of "
		"SmartMesh[%s]\n", wbd_ifnames, ifnames_list, non_map_ifnames);

	/* Traverse ifnames list */
	foreach(var_intf, ifnames_list, next_intf) {
		bool dsps_powerdown = FALSE;

		/* Copy interface name temporarily */
		WBDSTRNCPY(name, var_intf, sizeof(name) - 1);

		/* If a bss listed in wbd_ifnames, is in dsps power down state. Update the power
		 * down bitmap for that radio and create the slave object for it.
		 */
		if (find_in_list(wbd_ifnames, name)) {
			(void)get_ifname_unit(name, &unit, NULL);
			if ((unit >= 0) && (unit < NBITS(self_device->power_down_radio_bitmap))) {
				snprintf(radio_ifname, sizeof(radio_ifname), "wl%d", unit);
				ret = wbd_slave_validate_dsps_powerdown(radio_ifname, FALSE);
				if (ret == WBDE_OK) {
					dsps_powerdown = TRUE;
					setbit(&self_device->power_down_radio_bitmap, unit);
					WBD_INFO("Interface %s is in DSPS power down state. "
						"Updated power down bitmap 0x%x\n", radio_ifname,
						self_device->power_down_radio_bitmap);
				}
			}
		}

		/* Check if valid Wireless Interface and its Primary Radio is enabled or not */
		if (!blanket_is_interface_enabled(name, TRUE, &ret) && !dsps_powerdown) {
			continue;
		}

		/* Get Prefix from OS specific interface name */
		blanket_get_interface_prefix(name, prefix, sizeof(prefix));

		/* Do not consider this BSS if this ifname is present in the non map BSS
		 * ifname list. Means, do not add it to nonmap BSS(which we should delete) and
		 * do not create slave item for it
		 */
		if (find_in_list(non_map_ifnames, name)) {
			WBD_INFO("ifname %s is in the list of ifnames managed outside of "
				"SmartMesh [%s]. Do not process it.\n",
				name, non_map_ifnames);
			continue;
		}

		/* Set scan_home_time for all radio */
		if (!blanket_is_interface_virtual(name)) {

			/* For 4365 with default scan_home_time 45ms beacon loss
			 * are observed during scan.
			 * For that validated corerev for each interface and
			 * set increased default scan_home_time as 60ms.
			 */
			blanket_get_revinfo(name, &rev);
			if (rev.corerev < 128) {
				blanket_set_scan_home_time(name, BKT_SCAN_HOME_TIME_LT128);
			}
		}

		/* Add only the BSS which is in WBD ifnames(MAP BSS). For non MAP BSS just update
		 * the count
		 */
		if (!find_in_list(wbd_ifnames, name)) {
			wbd_slave_increment_nonmap_bss_count(name, prefix);
			if (blanket_get_config_val_int(prefix, NVRAM_FORCED_INACTIVE, 0)) {
				WBD_INFO("ifname[%s] %s%s is 1. Add to forced inactive list\n",
					name, prefix, NVRAM_FORCED_INACTIVE);
				i5DmAddForcedInactiveMain(name,
					(int8)blanket_get_config_val_int(prefix, NVRAM_MLD_UNIT,
					-1));
			}
			continue;
		}

		/* Allocate & Initialize Slave Info struct for this Band, add to br0_slave_list */
		ret = wbd_ds_create_slave_for_band(info->wbd_slave, in_band, &slave);
		if (ret != WBDE_OK) {
			continue; /* Skip Slave creation for Invalid Interface */
		}

		/* Copy interface name to WBD Interface Info */
		WBDSTRNCPY(slave->wbd_ifr.ifr.ifr_name, name, IFNAMSIZ - 1);

		/* Initialize wlif module handle. */
		slave->wlif_hdl = wl_wlif_init(info->hdl, slave->wbd_ifr.ifr.ifr_name,
			NULL, NULL, appname);
		/* Assign common Slave Type and Uplink MAC to all Slaves on this device */
		slave->slave_type = slave_type;
	}

end:
	WBD_EXIT();

	/*
	 * This function can return WBDE_OK always. Even if wbd_wl_fill_interface_info() fails
	 * here, wbd_init_slave_item_timer_cb() function takes care of filling it at a later point
	 */
	return WBDE_OK;
}

/* This is to fill the slave item for Profile 1/2 disallowed case BHSTA not associated. */
void
wbd_slave_linkup_fill_interface_info(wbd_slave_item_t *slave, bool add_bss)
{
	int ret = WBDE_OK;
	unsigned char map;
	char *name;
	char tmp[WBD_MAX_BUF_256] = {0};
	i5_dm_device_type *self_device;
	i5_dm_interface_type *i5_ifr;
	i5_dm_bss_type *i5_bss;
	int reassoc_time = 0, bssehtmode;
	int mld_unit = -1;
	struct ether_addr ap_mld = ether_null;
	uint8 mlo_enab = 0;

	WBD_ENTER();

	if (!slave) {
		WBD_WARNING("Invalid slave\n");
		goto end;
	}

	name = slave->wbd_ifr.ifr.ifr_name;
	if (!slave->wbd_ifr.enabled &&
		(ret = wbd_wl_fill_interface_info(&slave->wbd_ifr)) != WBDE_OK) {
		WBD_DEBUG("Slave not enabled and fill interface failed for interface [%s]. \n",
			name);
		goto end;
	}

	/* Gets NVRAM settings for this Slave */
	wbd_slave_retrieve_nvram_config(slave);

	/* Init sta traffic info for slave, if present */
	if (!wbd_slave_check_taf_enable(slave)) {
		WBD_DEBUG("NVRAM taf_enable is not enable \n");
	}
	/* Initialize stamon module for Slave's interface */
	ret = wbd_ds_slave_stamon_init(slave);
	WBD_ASSERT();

	/* Get MAP and MLD unit */
	map = wbd_get_map_flags(slave->wbd_ifr.prefix);

	/* Add bss is set to true while wbd_slave item is initialized for each bss at the init time,
	 * processing link event etc.
	 * When nvram restarts is disabled, first each bss gets added to the ieee1905 lib and once
	 * all radios are configured we do initialize the wbd_slave item for each bss with add_bss
	 * being false.
	 */
	if (add_bss) {
		if ((blanket_get_mlo_enab(name, &mlo_enab) == WBDE_OK) && mlo_enab) {
			blanket_iovar_getint(name, "mld_unit", &mld_unit);
		}
		blanket_get_ap_mld(name, &ap_mld);
		WBD_INFO("map: 0x%x prefix: [%s] MLD unit [%d] Pseudo MLD MAC["MACF"]\n",
			map, slave->wbd_ifr.prefix, mld_unit, ETHER_TO_MACF(ap_mld));

		/* Add this BSS to the multiAP library */
		i5_bss = ieee1905_add_bss((unsigned char *)&slave->wbd_ifr.radio_mac,
			(unsigned char *)&slave->wbd_ifr.bssid,
			slave->wbd_ifr.blanket_ssid.SSID, slave->wbd_ifr.blanket_ssid.SSID_len,
			slave->wbd_ifr.chanspec, name, map,
			(unsigned char *)&ap_mld, (int8)mld_unit);
		if (!i5_bss) {
			WBD_ERROR("Failed to add BSS["MACF"] to MultiAP Library\n",
				ETHER_TO_MACF(slave->wbd_ifr.bssid));
			goto end;
		}

		i5_ifr = (i5_dm_interface_type*)WBD_I5LL_PARENT(i5_bss);
		i5_ifr->mapFlags |= i5_bss->mapFlags;
		I5_BSS_SET_BSS_ADDED_TO_HAPD(i5_bss);
		if ((i5_bss->mld_unit != mld_unit) || eacmp(i5_bss->mld_addr, &ap_mld)) {
			ieee1905_update_bss_mlo_info(i5_bss,
				(unsigned char*)&ap_mld, (int8)mld_unit);
		}

		/* Add/Update SSID to mld unit mapping table. This will be used after receiving
		 * M2 to get the mld unit for the corresponding SSID
		 */
		if (mld_unit >= 0) {
			wbd_slave_add_ssid_in_ssid_mldunit_map(&i5_bss->ssid, (int8)mld_unit);
		}
	} else {
		i5_bss = wbd_ds_get_self_i5_bss((unsigned char *)&slave->wbd_ifr.bssid, NULL);
		if (!i5_bss) {
			WBD_ERROR("Failed to find BSS["MACF"]\n",
				ETHER_TO_MACF(slave->wbd_ifr.bssid));
			goto end;
		}
		i5_ifr = (i5_dm_interface_type*)WBD_I5LL_PARENT(i5_bss);
	}

	/* Query the driver for bssehtmode and update the BSS flag. */
	if (blanket_get_subcmd_int(name, "eht", WL_EHT_CMD_BSSEHTMODE, &bssehtmode) == WBDE_OK) {
		if (bssehtmode == 0) {
			I5_BSS_SET_EHT_MODE_DISABLED(i5_bss);
			WBD_INFO("%s: EHT mode disabled (bssehtmode=%d)\n", name, bssehtmode);
		} else if (bssehtmode > 0) {
			I5_BSS_UNSET_EHT_MODE_DISABLED(i5_bss);
			WBD_INFO("%s: EHT mode enabled (bssehtmode=%d)\n", name, bssehtmode);
		}
	}

	if (nvram_match(strcat_r_s(slave->wbd_ifr.prefix, "dpp_role", tmp, sizeof(tmp)),
		"dpp_relay")) {
		i5_ifr->self_data->self_flags |= I5_IFR_SELF_FLAG_DPP_RELAY_SET;
		WBD_INFO("%s: DPP relay is already set\n", i5_bss->ifname);
	}

	/* On ethernet agents the autoconfig resp msg gets received before link up event.
	 * Which causes the backhaul bss to remain with incorrect macmode settings.
	 * Hence on receiving linkup event for backhaul bss, if controller device is found than
	 * unblocking the backhaul bss.
	 */
	WBD_SAFE_GET_I5_SELF_DEVICE(self_device, &ret);
	if (!I5_IS_CTRLAGENT(self_device->flags) && I5_IS_BSS_BACKHAUL(map) &&
		i5DmFindController()) {
		wbd_slave_block_unblock_backhaul_sta_assoc(1);
	}

	/* Set FBT reassoc time from NVRAM. From WLCONF, fbt_reassoc_time is not getting set somehow
	 * Till we fix it there we are setting it from WBD. Other FBT settings are getting set from
	 * CFG layer via hostapd.
	 */
	reassoc_time = blanket_get_config_val_int(slave->wbd_ifr.prefix, NVRAM_FBT_REASSOC_TIME, 0);
	if (reassoc_time > 0) {
		blanket_set_fbt_reassoc_time(name, reassoc_time);
	}

	/* Add all the associated clients. Do not add affiliated STAs from here, as all the BSS
	 * may not be get added at this time
	 */
	blanket_add_all_associated_stas(name, &slave->wbd_ifr.bssid, FALSE, NULL);

	/* Identify and Update the band in */
	ret = wbd_slave_update_band_type(name, slave);

	WBD_CHECK_MSG("Band[%d] ifname[%s] Slave["MACF"]. Faield to get chan info. %s\n",
		slave->band, name, ETHER_TO_MACF(slave->wbd_ifr.mac), wbderrorstr(ret));

#ifdef PLC_WBD
	if (slave_type == WBD_SLAVE_TYPE_PLC) {
		wbd_plc_get_local_plc_mac(&slave->parent->parent->plc_info,
			&slave->wbd_ifr.plc_mac);
	}
#endif /* PLC_WBD */

	WBD_INFO("Interface Info read success : ifname[%s] Slave["MACF"] BSSID["MACF"]\n",
		name, ETHER_TO_MACF(slave->wbd_ifr.mac), ETHER_TO_MACF(slave->wbd_ifr.bssid));
end:
	WBD_EXIT();
}

/* Read blanket slave NVRAMs */
static void
wbd_read_blanket_slave_nvrams(wbd_blanket_slave_t *bkt_slave)
{
	uint32 flags = 0;
	uint8 mlo_eht_mode = 0;
	WBD_ENTER();

	/* Get NVRAM : AP auto configuration search threshold */
	bkt_slave->n_ap_auto_config_search_thld = (uint8)blanket_get_config_val_uint(NULL,
		WBD_NVRAM_AP_CONFIG_SEARCH_THLD, WBD_DEF_AP_CONFIG_SEARCH_THLD);

	/* Get NVRAM : AP auto configuration search, bSTA Assoc threshold */
	bkt_slave->bsta_assoc_thld = blanket_get_config_val_uint(NULL,
		WBD_NVRAM_BSTA_ASSOC_THLD, WBD_DEF_BSTA_ASSOC_THLD);

	/* Get NVRAM : AP auto configuration search, bSTA poll period */
	bkt_slave->bsta_poll_period = blanket_get_config_val_uint(NULL,
		WBD_NVRAM_BSTA_POLL_PERIOD, WBD_DEF_BSTA_POLL_PERIOD);

	/* Get NVRAM : Channel Scan Capabilities Flags : OnBoot / Requested / Both */
	bkt_slave->scantype_flags = (uint8)blanket_get_config_val_uint(NULL,
		NVRAM_MAP_CHSCAN_SCANTYPE_FLAGS, DEF_MAP_CHSCAN_SCANTYPE_FLAGS);

	/* Get NVRAM : Slave flags */
	flags = blanket_get_config_val_uint(NULL, WBD_NVRAM_SLAVE_FLAGS, WBD_NVRAM_SLAVE_FLAGS_DEF);
	if (flags & WBD_NVRAM_SLAVE_FLAGS_KEEP_FH_BSS_UP) {
		bkt_slave->flags |= WBD_BKT_SLV_FLAGS_KEEP_FH_BSS_UP;
	}

	/* Get NVRAM : TXduration enabled or not to get Channel Utilization */
	if (blanket_get_config_val_int(NULL, WBD_NVRAM_USE_TX_IN_CHAN_UTIL,
		WBD_DEF_TX_IN_CHAN_UTIL)) {
		bkt_slave->flags |= WBD_BKT_SLV_FLAGS_TX_IN_CHAN_UTIL;
	} else {
		bkt_slave->flags &= ~WBD_BKT_SLV_FLAGS_TX_IN_CHAN_UTIL;
	}

	/* Get NVRAM : Busy = 100 - TxOp or not to get Channel Utilization */
	if (blanket_get_config_val_int(NULL, WBD_NVRAM_BUSY_100_TXOP,
		WBD_DEF_BUSY_100_TXOP)) {
		bkt_slave->flags |= WBD_BKT_SLV_FLAGS_BUSY_100_TXOP;
	} else {
		bkt_slave->flags &= ~WBD_BKT_SLV_FLAGS_BUSY_100_TXOP;
	}

	/* Get NVRAM : Agent should Exclude Pref = 0 Chanspecs  */
	if (blanket_get_config_val_int(NULL, NVRAM_MAP_AGNT_EXCLD_PREF0_CH,
		DEF_MAP_AGNT_EXCLD_PREF0_CH)) {
		bkt_slave->flags |= WBD_BKT_SLV_FLAGS_EXCL_PREF0_CH;
	} else {
		bkt_slave->flags &= ~WBD_BKT_SLV_FLAGS_EXCL_PREF0_CH;
	}

	/* Get NVRAM : DPP Start Chirping on Onboot or not */
	if (blanket_get_config_val_int(NULL, NVRAM_MAP_DPP_ONBOOT_START_CHIRP,
		DEF_MAP_DPP_ONBOOT_START_CHIRP)) {
		bkt_slave->flags |= WBD_BKT_SLV_FLAGS_DPP_ONBOOT_START_CHIRP;
	} else {
		bkt_slave->flags &= ~WBD_BKT_SLV_FLAGS_DPP_ONBOOT_START_CHIRP;
	}

	/* Get NVRAM : only unicast traffic in Associated STA Traffic Stats TLV or not */
	if (blanket_get_config_val_int(NULL, WBD_NVRAM_ONLY_UC_IN_TRAFFIC_STATS,
		WBD_DEF_ONLY_UC_IN_TRAFFIC_STATS)) {
		bkt_slave->flags |= WBD_BKT_SLV_FLAGS_ONLY_UC_IN_TRAFFIC_STATS;
	} else {
		bkt_slave->flags &= ~WBD_BKT_SLV_FLAGS_ONLY_UC_IN_TRAFFIC_STATS;
	}

	/* Get NVRAM : Apply configuration changes using nvram restart or not */
	if (blanket_get_config_val_int(NULL, WBD_NVRAM_APPLY_CONFIG_WITH_RESTART,
		WBD_DEF_CONFIG_WITH_RESTART)) {
		bkt_slave->flags |= WBD_BKT_SLV_FLAGS_CFG_WITH_RESTART;
	} else {
		bkt_slave->flags &= ~WBD_BKT_SLV_FLAGS_CFG_WITH_RESTART;
	}

	bkt_slave->max.tm_dpp_chirp = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_DPP_CHIRP, WBD_TM_DPP_CHIRP);

	bkt_slave->max.tm_dpp_chirp_in_search = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_DPP_CHIRP_IN_SEARCH, WBD_TM_DPP_CHIRP_IN_SEARCH);

	bkt_slave->max.cnt_dpp_chirp_in_search = blanket_get_config_val_uint(NULL,
		WBD_NVRAM_CNT_DPP_CHIRP_IN_SEARCH, WBD_CNT_DPP_CHIRP_IN_SEARCH);

	/* If the DPP credentials are present, then it is DPP onboarded */
	if (wbd_hapd_is_dpp_nvrams_set(WBD_HS_MAP_AGENT_PREFIX, NULL) &&
		(atoi(blanket_nvram_safe_get(NVRAM_MAP_ONBOARDED)))) {
		bkt_slave->flags |= WBD_BKT_SLV_FLAGS_DPP_ONBOARDED;
	} else {
		bkt_slave->flags &= ~WBD_BKT_SLV_FLAGS_DPP_ONBOARDED;
	}

	bkt_slave->wbd_fbt_agt = blanket_get_config_val_int(NULL,
		WBD_NVRAM_FBT_ON_AGT, WBD_FBT_NOT_DEFINED);

	bkt_slave->max.tm_assoclist_monitor = blanket_get_config_val_int(NULL,
		WBD_NVRAM_TM_ASSOCLIST_MONITOR, WBD_TM_SLV_ASSOCLIST_MONITOR);

	/* Get NVRAM : MLO EHT Mode */
	mlo_eht_mode = (uint8)blanket_get_config_val_int(NULL, WBD_NVRAM_MAP_MLO_EHT_MODE, 0);
	if (mlo_eht_mode & 0x01) {
		bkt_slave->flags |= WBD_BKT_SLV_FLAGS_ENB_BSS_MLO_MODE;
	} else {
		bkt_slave->flags &= ~WBD_BKT_SLV_FLAGS_ENB_BSS_MLO_MODE;
	}

	if (mlo_eht_mode & 0x02) {
		bkt_slave->flags |= WBD_BKT_SLV_FLAGS_ENB_BSS_EHT_MODE;
	} else {
		bkt_slave->flags &= ~WBD_BKT_SLV_FLAGS_ENB_BSS_EHT_MODE;
	}

	WBD_INFO("AP Auto Config Search Treshold[%d] scantype_flags[%d] Slave Flags[0x%x] "
		"%s=%d %s=%d %s=%u %s=%d %s=%d %s=%d %s=%d\n",
		bkt_slave->n_ap_auto_config_search_thld, bkt_slave->scantype_flags,
		bkt_slave->flags,
		WBD_NVRAM_TM_DPP_CHIRP, bkt_slave->max.tm_dpp_chirp,
		WBD_NVRAM_TM_DPP_CHIRP_IN_SEARCH, bkt_slave->max.tm_dpp_chirp_in_search,
		WBD_NVRAM_CNT_DPP_CHIRP_IN_SEARCH, bkt_slave->max.cnt_dpp_chirp_in_search,
		WBD_NVRAM_FBT_ON_AGT, bkt_slave->wbd_fbt_agt,
		WBD_NVRAM_BSTA_ASSOC_THLD, bkt_slave->bsta_assoc_thld,
		WBD_NVRAM_BSTA_POLL_PERIOD, bkt_slave->bsta_poll_period,
		WBD_NVRAM_TM_ASSOCLIST_MONITOR, bkt_slave->max.tm_assoclist_monitor);

	WBD_EXIT();
}

/* Receive the DPP TCP message from the HOSTAPD */
static void
wbd_slave_process_dpp_tcp_client_rx(bcm_usched_handle *handle, void *arg,
	bcm_usched_fds_entry_t *entry)
{
	wbd_info_t *info = (wbd_info_t*)wbd_get_ginfo();
	wbd_dpp_chirp_item_t *dpp_chirp_item = NULL;
	int ret = WBDE_OK, sockfd = entry->fd;
	WBD_ENTER();

	WBD_INFO("Client Socket %d (created from server) got DPP TCP message from Hostapd\n",
		sockfd);

	/* Find chirp item based on the socket */
	dpp_chirp_item = wbd_ds_find_dpp_chirp(info, sockfd, NULL, NULL, 0);
	if (!dpp_chirp_item) {
		WBD_WARNING("Didn't find DPP chirp item for client socket %d to process DPP TCP "
			"message received from Hostapd\n", sockfd);
		goto end;
	}

	/* Read DPP TCP message from Hostapd and process it */
	ret = wbd_receive_and_process_dpp_tcp_data(sockfd, dpp_chirp_item, WBD_HAPD_STANDALONE);

	if (ret != WBDE_OK) {

		/* For Ethernet Onboarding, Agent Clear DPP Onboarding State */
		if (dpp_chirp_item->flags & WBD_DPP_CHIRP_FLAGS_USE_DIRECT_ENCAP) {

			wbd_ds_clear_slave_dpp_onboarding_state(dpp_chirp_item);
			goto end;
		}

		/* For Wi-Fi Onboarding:
		 * After sending presence announcement, Proxy Agent gets authentication request from
		 * controller. Once Proxy Agent gets authentication request, Proxy Agent stores it
		 * and waits for next presence announcement from the enrollee. If the next presence
		 * announcement from enrollee takes more than 20 seconds, Hostapd closes the socket
		 * and Proxy Agent gets notification saying socket is closed. But, if Proxy Agent
		 * removes the DPP chirp item Proxy Agent will loose the Authentication request.
		 * So, if the authentication request is recieved from the controller and it is not
		 * sent to enrollee, just close the socket and remove socket from scheduler. Anyway
		 * once the DPP onboarding time expires Proxy Agent removes the DPP chirp item
		 */
		if ((dpp_chirp_item->flags & WBD_DPP_CHIRP_FLAGS_RECV_AUTH) &&
			(dpp_chirp_item->flags & WBD_DPP_CHIRP_FLAGS_SENT_AUTH)) {
			wbd_ds_free_dpp_chirp_item(info, dpp_chirp_item);
		} else {
			wbd_ds_remove_scheduled_socket(dpp_chirp_item);
		}
	}

end:
	WBD_EXIT();
	return;
}

/* Process the Proxied Encap DPP Message recieved from the controller */
static void
wbd_slave_process_dpp_proxied_encap(i5_1905_encap_dpp_t *dpp_1905_encap,
	i5_dpp_chirp_value_t *dpp_chirp, unsigned char *neighbor_al_mac)
{
	int ret = WBDE_OK;
	wbd_info_t *info = (wbd_info_t*)wbd_get_ginfo();
	wbd_dpp_chirp_item_t *dpp_chirp_item;
	WBD_ENTER();

	WBD_INFO("Received Proxied Encap DPP Message from "MACF". Flags[0x%x], EnrolleMAC["MACF"], "
		"Frame Type[%d], Frame Length[%d]\n",
		ETHERP_TO_MACF(neighbor_al_mac), dpp_1905_encap->flags,
		ETHERP_TO_MACF(dpp_1905_encap->enrollee_mac), dpp_1905_encap->frame_type,
		dpp_1905_encap->frame_length);

	/* Find chirp item based on the enrollee MAC */
	dpp_chirp_item = wbd_ds_find_dpp_chirp(info, INVALID_SOCKET,
		(struct ether_addr*)dpp_1905_encap->enrollee_mac, NULL, 0);
	if (!dpp_chirp_item) {
		WBD_WARNING("Didn't find DPP chirp item for enrollee "MACF". Frame type %u\n",
			ETHERP_TO_MACF(dpp_1905_encap->enrollee_mac), dpp_1905_encap->frame_type);
		goto end;
	}

	/* If the socket is invalid Proxy Agent cannot send the data to Hostapd */
	if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
		WBD_WARNING("Socket is Invalid for enrollee "MACF". Frame Type %u\n",
			ETHERP_TO_MACF(dpp_1905_encap->enrollee_mac), dpp_1905_encap->frame_type);
		goto end;
	}

	/* Store the authentication request and send it when Proxy Agent gets next presence
	 * announcement
	 */
	if (((dpp_1905_encap->frame_type == I5_DPP_PUB_AF_AUTHENTICATION_REQ) ||
		(dpp_1905_encap->frame_type == I5_DPP_PUB_AF_RECONFIG_AUTH_REQ))&&
		dpp_1905_encap->frame_length) {
		WBD_INFO("It's Authentication Request Frame so, store it in DPP chirp item for "
			"enrollee "MACF" And send it to enrollee after recieving next presence "
			"announcement\n",
			ETHERP_TO_MACF(dpp_1905_encap->enrollee_mac));

		/* If authentication request has been recieved already free the memory and store
		 * the new one
		 */
		if (dpp_chirp_item->auth_req) {
			WBD_DEBUG("Free existing Authentication Request Frame of enrollee "MACF"\n",
				ETHERP_TO_MACF(dpp_1905_encap->enrollee_mac));
			free(dpp_chirp_item->auth_req);
			dpp_chirp_item->auth_req_len = 0;
		}

		dpp_chirp_item->auth_req = (uint8*)wbd_malloc(dpp_1905_encap->frame_length, &ret);
		WBD_ASSERT_MSG("%s for storing Authentication Request in DPP chirp item\n",
			wbderrorstr(ret));

		memcpy(dpp_chirp_item->auth_req, dpp_1905_encap->frame,
			dpp_1905_encap->frame_length);
		dpp_chirp_item->auth_req_len = dpp_1905_encap->frame_length;

		dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_RECV_AUTH;

		/* Do not send the message. Send it when Proxy Agent gets next presence
		 * announcement
		 */
		goto end;
	} else if ((dpp_1905_encap->frame_type == I5_DPP_PUB_AF_AUTHENTICATION_RESP)) {
		dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_RECV_AUTH_RESP;
	}

	/* Send the proxied encap DPP message as DPP TCP message to Hostapd */
	ret = wbd_sock_send_dpp_tcp_message(dpp_chirp_item->sockfd, dpp_1905_encap->frame,
		dpp_1905_encap->frame_length);

end:
	if (ret != WBDE_OK) {
		wbd_ds_free_dpp_chirp_item(info, dpp_chirp_item);
	}
	WBD_EXIT();
	return;
}

/* Process Direct Encap DPP Msg recieved from Controller, Forward it to Standalone Supplicant */
static void
wbd_slave_process_dpp_direct_encap_common(i5_direct_encap_dpp_t *dpp_direct_encap,
	unsigned char *neighbor_al_mac)
{
	int ret = WBDE_OK;
	wbd_info_t *info = (wbd_info_t*)wbd_get_ginfo();
	i5_dm_device_type *self_device = i5DmGetSelfDevice();
	wbd_dpp_chirp_item_t *dpp_chirp_item = NULL;
	WBD_ENTER();

	WBD_ASSERT_ARG(dpp_direct_encap, WBDE_INV_ARG);

	WBD_INFO("Enrollee Agent["MACF"] Received Direct Encap DPP Message from "
		"Controller["MACF"]: Frame Type[%u], Frame Length[%d]. "
		"Forward it to Standalone Supplicant.\n",
		ETHERP_TO_MACF(self_device->DeviceId), ETHERP_TO_MACF(neighbor_al_mac),
		dpp_direct_encap->frame_type, dpp_direct_encap->frame_length);

	/* Find chirp item matching Enrollee Agent AL MAC */
	dpp_chirp_item = wbd_ds_find_dpp_chirp(info, INVALID_SOCKET,
		(struct ether_addr*)self_device->DeviceId, NULL, 0);

	if (!dpp_chirp_item) {
		WBD_WARNING("Didn't find DPP chirp item for Enrollee Agent["MACF"] to send "
			"DPP TCP message to Standalone Supplicant. Frame Type[%u]\n",
			ETHERP_TO_MACF(self_device->DeviceId), dpp_direct_encap->frame_type);
		goto end;
	}

	/* If the socket is invalid Enrollee Agent cannot send the data to Standalone Supplicant */
	if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
		WBD_WARNING("Client Socket is Invalid for Enrollee Agent["MACF"] to send "
			"DPP TCP message to Standalone Supplicant. Frame Type[%u]\n",
			ETHERP_TO_MACF(self_device->DeviceId), dpp_direct_encap->frame_type);
		goto end;
	}

	/* Send the Direct Encap DPP message as DPP TCP message to Standalone Supplicant */
	ret = wbd_sock_send_dpp_tcp_message(dpp_chirp_item->sockfd, dpp_direct_encap->frame,
		dpp_direct_encap->frame_length);

end:
	/* If any error, Agent Clear DPP Onboarding State */
	if (ret != WBDE_OK) {
		wbd_ds_clear_slave_dpp_onboarding_state(dpp_chirp_item);
	}
	WBD_EXIT();
	return;
}

/* 1905 EAPOL M1 wait timer callback */
static void
wbd_slave_1905_eapol_m1_wait_timer_cb(bcm_usched_handle *hdl, void *arg)
{
	i5_dm_device_type *i5_peer_device = (i5_dm_device_type *)arg;
	i5_dm_network_topology_type *i5_topology = ieee1905_get_datamodel();
	WBD_ENTER();

	WBD_INFO("1905 EAPOL M1 wait timer callback\n");

	/* Unset flag to indicate NIP is not in progress from supplicant */
	I5_TOPO_UNSET_SUPP_NIP_IN_PROGRESS(i5_topology);
	/* Unset flag to indicate NIP has not started with the device */
	I5_DEV_UNSET_NIP_STARTED(i5_peer_device);

	/* Create timer to start the NIP */
	wbd_slave_create_start_nip_timer(i5_peer_device);

	WBD_EXIT();
}

/* Create timer to check whether we get 1905 EAPOL M1. Because we should start NIP again if we
 * don't get
 */
static void
wbd_slave_create_1905_eapol_m1_wait_timer(i5_dm_device_type *i5_peer_device)
{
	int ret;
	wbd_info_t *info = wbd_get_ginfo();
	WBD_ENTER();

	wbd_remove_timers(info->hdl, wbd_slave_1905_eapol_m1_wait_timer_cb, i5_peer_device);

	WBD_DEBUG("Create 1905 EAPOL M1 wait timer for device "MACF" Timeout %u\n",
		ETHERP_TO_MACF(i5_peer_device->DeviceId), WBD_1905_EAPOL_M1_WAIT_TIMEOUT);
	ret = wbd_add_timers(info->hdl, i5_peer_device,
		WBD_SEC_MICROSEC(WBD_1905_EAPOL_M1_WAIT_TIMEOUT),
		wbd_slave_1905_eapol_m1_wait_timer_cb, 0);
	if (ret != WBDE_OK) {
		WBD_WARNING("Interval[%d] Failed to create 1905 EAPOL M1 wait timer with "
			"device "MACF"\n", WBD_1905_EAPOL_M1_WAIT_TIMEOUT,
			ETHERP_TO_MACF(i5_peer_device->DeviceId));
	}

	WBD_EXIT();
	return;
}

/* Process DPP Peer Discovery Response Frame recieved from Other Agent */
static void
wbd_slave_process_dpp_direct_peer_disc_resp(i5_direct_encap_dpp_t *dpp_direct_encap,
	unsigned char *neighbor_al_mac)
{
	int ret = WBDE_OK;
	wbd_info_t *info = wbd_get_ginfo();
	i5_dm_device_type *ctrl_device = i5DmFindController();
	i5_dm_device_type *i5_device;
	bool is_peer_controller = 0;
	WBD_ENTER();

	WBD_ASSERT_ARG(ctrl_device, WBDE_AGENT_NT_JOINED);
	is_peer_controller = (eacmp(ctrl_device->DeviceId, neighbor_al_mac) == 0);

	WBD_INFO("Agent Received DPP Peer Discovery Response Frame from "MACF". "
		"Process it. Is_Peer_Controller[%d] payload[%p] payload_len[%d]\n",
		ETHERP_TO_MACF(neighbor_al_mac), is_peer_controller,
		dpp_direct_encap->frame, dpp_direct_encap->frame_length);

	WBD_SAFE_FIND_I5_DEVICE(i5_device, neighbor_al_mac, &ret);

	wbd_remove_timers(info->hdl, wbd_slave_nip_response_wait_timer_cb, i5_device);

	/* Create timer to wait for 1905 EAPOL M1. If not recieved has to start NIP */
	wbd_slave_create_1905_eapol_m1_wait_timer(i5_device);

	/* Process NIP, Process Peer Discovery Resp Frame */
	WBD_INFO("Agent Processing Network Introduction Protocol to derive PMKSA "
		"for Peer Device["MACF"]\n", ETHERP_TO_MACF(neighbor_al_mac));
	wbd_supp_send_map_add_dev(info, neighbor_al_mac, is_peer_controller, dpp_direct_encap);

end:
	WBD_EXIT();
	return;
}

/* Process DPP Peer Discovery Request Frame recieved from Other Agent */
static void
wbd_slave_process_dpp_direct_peer_disc_req(i5_direct_encap_dpp_t *dpp_direct_encap,
	unsigned char *neighbor_al_mac)
{
	int ret = WBDE_OK;
	wbd_info_t *info = wbd_get_ginfo();
	i5_dm_device_type *i5_device;
	i5_dm_network_topology_type *i5_topology = ieee1905_get_datamodel();
	WBD_ENTER();

	WBD_INFO("Agent Received DPP Peer Discovery Request Frame from "MACF". "
		"Process it. payload[%p] payload_len[%d]\n",
		ETHERP_TO_MACF(neighbor_al_mac),
		dpp_direct_encap->frame, dpp_direct_encap->frame_length);

	/* If the device has sent BSS configuration request and not yet received agent list, it can
	 * wait before accepting any peer discovery request. Anyway it will start the NIP with
	 * all the agents after receiving agent list
	 */
	if (I5_TOPO_IS_ENR_PROCESS_AGENTLIST(i5_topology)) {
		WBD_INFO("Device has sent BSS configuration request and Agent List is not yet "
			"received from controller. So Do not process peer dsicovery request from "
			"neighbor "MACF"\n", ETHERP_TO_MACF(neighbor_al_mac));
		goto end;
	}

	WBD_SAFE_FIND_I5_DEVICE(i5_device, neighbor_al_mac, &ret);

	/* If the NIP has started with this device and it is initiated by this device from
	 * supplicant, then no need accept peer discovery request. Or else, the EAPOL will happen
	 * in paralell and PTK may be different
	 */
	if (I5_DEV_IS_NIP_STARTED(i5_device) &&
		I5_TOPO_IS_SUPP_NIP_IN_PROGRESS(i5_topology)) {
		WBD_INFO("NIP Already in progress with Device "MACF" at "
			"Supplicant. Do not process now\n",
			ETHERP_TO_MACF(i5_device->DeviceId));
		goto end;
	}

	/* Process NIP, Agent Process Peer Discovery Req Frame, Send Peer Discovery Resp */
	WBD_INFO("Agent Processing Network Introduction Protocol to derive PMKSA "
		"for Peer Device["MACF"]\n", ETHERP_TO_MACF(neighbor_al_mac));
	ret = wbd_hapd_send_map_add_dev(info, neighbor_al_mac, dpp_direct_encap);
	if (ret == WBDE_OK) {
		/* set flag to indicate NIP has started in Hostapd */
		I5_TOPO_SET_HAPD_NIP_IN_PROGRESS(i5_topology);
		/* set flag to indicate NIP has started with this device */
		I5_DEV_SET_NIP_STARTED(i5_device);
	}

end:
	WBD_EXIT();
	return;
}

/* For Ethernet Onboarding, Enrollee Agent's DPP Auth Req Wait Timer callback */
static void
wbd_slave_auth_req_wait_timer_cb(bcm_usched_handle *hdl, void *arg)
{
	int ret;
	wbd_dpp_chirp_item_t *dpp_chirp_item = (wbd_dpp_chirp_item_t*)arg;
	WBD_ENTER();

	WBD_ASSERT_ARG(dpp_chirp_item, WBDE_INV_ARG);

	WBD_INFO("DPP Ethernet Onboarding: Timeout Timer Callback "
		"Waiting for DPP Authentication Request for Enrollee "MACF"\n",
		ETHER_TO_MACF(dpp_chirp_item->enrollee_mac));

	/* DPP Authentication Request not received yet after AP-Autoconfiguration Resp
	 * received with matching chirp, Agent Clear DPP Onboarding State
	 */
	wbd_ds_clear_slave_dpp_onboarding_state(dpp_chirp_item);

end:
	WBD_EXIT();
}

/* For Ethernet Onboarding, Enrollee Agent received AP-Autoconfiguration Resp Msg
 * from Controller that includes a DPP Chirp Value TLV with the Hash Value field matching its own.
 * Now Enrollee Agent shall wait for DPP_TIMER (10 sec) for Controller to send
 * DPP Authentication Request, Creating an DPP Auth Req Wait Timer for the same.
 */
static void
wbd_slave_create_auth_req_wait_timer(wbd_dpp_chirp_item_t *dpp_chirp_item)
{
	int ret;
	wbd_info_t *info = wbd_get_ginfo();
	WBD_ENTER();

	wbd_remove_timers(info->hdl, wbd_slave_auth_req_wait_timer_cb, dpp_chirp_item);

	WBD_INFO("Agent Create DPP Authentication Request wait timer Timeout %u\n",
		WBD_TM_SLV_AUTH_REQ_WAIT);
	ret = wbd_add_timers(info->hdl, (void *)dpp_chirp_item,
		WBD_SEC_MICROSEC(WBD_TM_SLV_AUTH_REQ_WAIT),
		wbd_slave_auth_req_wait_timer_cb, 0);
	if (ret != WBDE_OK) {
		WBD_WARNING("Interval[%d] Agent Failed to Create "
			"DPP Authentication Request wait timer\n", WBD_TM_SLV_AUTH_REQ_WAIT);
	}

	WBD_EXIT();
	return;
}

/* Process DPP Authentication Request Frame recieved from Controller,
 * Forward it to Standalone Supplicant
 */
static void
wbd_slave_process_dpp_direct_auth_req(i5_direct_encap_dpp_t *dpp_direct_encap,
	unsigned char *neighbor_al_mac)
{
	int ret = WBDE_OK;
	wbd_info_t *info = wbd_get_ginfo();
	i5_dm_device_type *self_device = i5DmGetSelfDevice();
	wbd_dpp_chirp_item_t *dpp_chirp_item = NULL;
	WBD_ENTER();

	WBD_ASSERT_ARG(dpp_direct_encap, WBDE_INV_ARG);
	WBD_ASSERT_ARG(dpp_direct_encap->frame_length, WBDE_INV_ARG);

	WBD_INFO("Enrollee Agent "MACF" Received DPP Authentication Req Frame from "
		"Controller["MACF"]: payload[%p] payload_len[%d]. "
		"Forward it to Standalone Supplicant.\n",
		ETHERP_TO_MACF(self_device->DeviceId), ETHERP_TO_MACF(neighbor_al_mac),
		dpp_direct_encap->frame, dpp_direct_encap->frame_length);

	/* Do the : wbd_slave_process_dpp_direct_encap_common processing
	 * Find chirp item matching Enrollee Agent AL MAC
	 */
	dpp_chirp_item = wbd_ds_find_dpp_chirp(info, INVALID_SOCKET,
		(struct ether_addr*)self_device->DeviceId, NULL, 0);

	if (!dpp_chirp_item) {
		WBD_WARNING("Didn't find DPP chirp item for Enrollee Agent["MACF"] to send "
			"DPP TCP message to Standalone Supplicant. Frame Type[%u]\n",
			ETHERP_TO_MACF(self_device->DeviceId), dpp_direct_encap->frame_type);
		goto end;
	}

	/* If the socket is invalid Enrollee Agent cannot send the data to Standalone Supplicant */
	if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
		WBD_WARNING("Client Socket is Invalid for Enrollee Agent["MACF"] to send "
			"DPP TCP message to Standalone Supplicant. Frame Type[%u]\n",
			ETHERP_TO_MACF(self_device->DeviceId), dpp_direct_encap->frame_type);
		goto end;
	}

	/* DPP Authentication Request received just after AP-Autoconfiguration Resp
	 * received with matching chirp, Agent shall Stop DPP Auth Req Wait Timer Now
	 */
	wbd_remove_timers(info->hdl, wbd_slave_auth_req_wait_timer_cb, dpp_chirp_item);

	/* Store the authentication request and send it */
	WBD_INFO("It's Authentication Request Frame so, store it in DPP chirp item for "
		"Enrollee Agent["MACF"] And Send it.\n",
		ETHERP_TO_MACF(self_device->DeviceId));

	/* If authentication request has been recieved already free the memory and store
	 * the new one
	 */
	if (dpp_chirp_item->auth_req) {
		WBD_DEBUG("Free existing Authentication Request Frame of "
			"Enrollee Agent["MACF"]\n", ETHERP_TO_MACF(self_device->DeviceId));
		free(dpp_chirp_item->auth_req);
		dpp_chirp_item->auth_req_len = 0;
	}

	dpp_chirp_item->auth_req = (uint8*)wbd_malloc(dpp_direct_encap->frame_length, &ret);
	WBD_ASSERT_MSG("%s for storing Authentication Request in DPP chirp item\n",
		wbderrorstr(ret));

	memcpy(dpp_chirp_item->auth_req, dpp_direct_encap->frame,
		dpp_direct_encap->frame_length);
	dpp_chirp_item->auth_req_len = dpp_direct_encap->frame_length;
	dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_RECV_AUTH;

	/* Send the message, as Agent is Enrollee and it can directly forward
	 * DPP Authentication Request to its Standalone Supplicant
	 */
	WBD_INFO("DPP Authentication Request for Enrollee Agent["MACF"] Already present in "
		"the Enrollee Agent. So, send it to Standalone Supplicant on socket %d\n",
		ETHERP_TO_MACF(self_device->DeviceId), dpp_chirp_item->sockfd);
	ret = wbd_sock_send_dpp_tcp_message(dpp_chirp_item->sockfd, dpp_chirp_item->auth_req,
		dpp_chirp_item->auth_req_len);

end:
	/* If any error, Agent Clear DPP Onboarding State */
	if (ret != WBDE_OK) {
		wbd_ds_clear_slave_dpp_onboarding_state(dpp_chirp_item);
	}
	WBD_EXIT();
	return;
}

/* Process the Direct Encap DPP Message recieved from the Controller/Other Agent */
static void
wbd_slave_process_dpp_direct_encap(i5_direct_encap_dpp_t *dpp_direct_encap,
	unsigned char *neighbor_al_mac)
{
	wbd_dpp_pub_act_frame_t *pub_ptr;
	WBD_ENTER();

	/* Decode DPP Action Frame Header */
	pub_ptr = (wbd_dpp_pub_act_frame_t *)dpp_direct_encap->frame;
	WBD_INFO("Enrollee Agent Received Direct Encap DPP Message from "MACDBG". "
		"Action[%d] Length[%d]\n", MAC2STRDBG(neighbor_al_mac),
		pub_ptr->action, dpp_direct_encap->frame_length);

	switch (pub_ptr->action) {

		case WBD_DPP_PUB_AF_GAS_INITIAL_REQ:
		case WBD_DPP_PUB_AF_GAS_INITIAL_RESP:
		{
			/* Process DPP GAS Public Action Frame Received from Controller */
			wbd_slave_process_dpp_direct_encap_common(
				dpp_direct_encap, neighbor_al_mac);
			break;
		}

		case DOT11_PUB_ACTION_VENDOR_SPEC:
		{
			/* Process DPP Public Action Frame Received from Controller/Other Agent */
			dpp_direct_encap->frame_type = pub_ptr->dpp_frame_type;
			switch (dpp_direct_encap->frame_type) {

				case I5_DPP_PUB_AF_PEER_DISCOVERY_REQ:
					wbd_slave_process_dpp_direct_peer_disc_req(
						dpp_direct_encap, neighbor_al_mac);
					break;

				case I5_DPP_PUB_AF_PEER_DISCOVERY_RESP:
					wbd_slave_process_dpp_direct_peer_disc_resp(
						dpp_direct_encap, neighbor_al_mac);
					break;

				case I5_DPP_PUB_AF_AUTHENTICATION_REQ:
					wbd_slave_process_dpp_direct_auth_req(
						dpp_direct_encap, neighbor_al_mac);
					break;

				default:
					wbd_slave_process_dpp_direct_encap_common(
						dpp_direct_encap, neighbor_al_mac);
					break;
			}
			break;
		}

		default:
		{
			WBD_INFO("Unknown Action Frame Received from Enrollee Agent. "
				"Skip Processing.\n");
			break;
		}
	}

	WBD_EXIT();
	return;
}

/* NIP response wait timer callback */
static void
wbd_slave_nip_response_wait_timer_cb(bcm_usched_handle *hdl, void *arg)
{
	i5_dm_device_type *i5_peer_device = (i5_dm_device_type *)arg;
	i5_dm_network_topology_type *i5_topology = ieee1905_get_datamodel();
	WBD_ENTER();

	WBD_DEBUG("NIP Response wait timer callback\n");

	/* Unset flag to indicate NIP is not in progress from supplicant */
	I5_TOPO_UNSET_SUPP_NIP_IN_PROGRESS(i5_topology);
	/* Unset flag to indicate NIP has not started with the device */
	I5_DEV_UNSET_NIP_STARTED(i5_peer_device);

	/* Create timer to start the NIP */
	wbd_slave_create_start_nip_timer(i5_peer_device);

	WBD_EXIT();
}

/* Create timer to check whether we get peer discovery response or not. Because we should start
 * again if we don't get
 */
static void
wbd_slave_create_nip_response_wait_timer(i5_dm_device_type *i5_peer_device)
{
	int ret;
	wbd_info_t *info = wbd_get_ginfo();
	WBD_ENTER();

	wbd_remove_timers(info->hdl, wbd_slave_nip_response_wait_timer_cb, i5_peer_device);

	WBD_DEBUG("Create NIP response wait timer for device "MACF" Timeout %u\n",
		ETHERP_TO_MACF(i5_peer_device->DeviceId), WBD_NIP_RESPONSE_WAIT_TIMEOUT);
	ret = wbd_add_timers(info->hdl, i5_peer_device,
		WBD_SEC_MICROSEC(WBD_NIP_RESPONSE_WAIT_TIMEOUT),
		wbd_slave_nip_response_wait_timer_cb, 0);
	if (ret != WBDE_OK) {
		WBD_WARNING("Interval[%d] Failed to create NIP response wait timer with "
			"device "MACF"\n", WBD_NIP_RESPONSE_WAIT_TIMEOUT,
			ETHERP_TO_MACF(i5_peer_device->DeviceId));
	}

	WBD_EXIT();
	return;
}

/* Start the NIP with a device */
static int
wbd_slave_start_nip(i5_dm_device_type *i5_peer_device)
{
	int ret = -1;
	wbd_info_t *info = wbd_get_ginfo();
	i5_dm_network_topology_type *i5_topology = ieee1905_get_datamodel();
	WBD_ENTER();

	WBD_INFO("Start NIP with device "MACF"\n", ETHERP_TO_MACF(i5_peer_device->DeviceId));

	/* Do not start if the NIP is in progress with supplicant */
	if (I5_TOPO_IS_SUPP_NIP_IN_PROGRESS(i5_topology)) {
		WBD_INFO("NIP is in progress in supplicant so, delay it.\n");
		goto end;
	}

	/* Start NIP, Create Peer Discovery Req Frame and Send to Driver None */
	ret = wbd_supp_send_map_start_nip(info, i5_peer_device->DeviceId);
	WBD_ASSERT();

	/* set flag to indicate NIP has started from supplicant */
	I5_TOPO_SET_SUPP_NIP_IN_PROGRESS(i5_topology);
	/* set flag to indicate NIP has started with device */
	I5_DEV_SET_NIP_STARTED(i5_peer_device);
	/* Create timer to check whether we get peer discovery response or not. Because we should
	 * start again if we don't get
	 */
	wbd_slave_create_nip_response_wait_timer(i5_peer_device);

end:
	WBD_EXIT();
	return ret;
}

/* Start NIP with agent's timer callback */
static void
wbd_slave_start_nip_timer_cb(bcm_usched_handle *hdl, void *arg)
{
	int ret = -1;
	i5_dm_device_type *i5_peer_device = (i5_dm_device_type *)arg;
	WBD_ENTER();

	WBD_DEBUG("Start NIP with device "MACF" Timer Callback\n",
		ETHERP_TO_MACF(i5_peer_device->DeviceId));

	/* If the NIP is started or completed with this device, No need to do it */
	if (I5_DEV_IS_NIP_STARTED(i5_peer_device) || I5_DEV_IS_NIP_COMPLETED(i5_peer_device)) {
		WBD_INFO("Already NIP has %s with "MACF". Do not start "
			"again\n",
			(I5_DEV_IS_NIP_STARTED(i5_peer_device) ? "Started" : "Completed"),
			ETHERP_TO_MACF(i5_peer_device->DeviceId));
		ret = WBDE_OK;
		goto end;
	}

	ret = wbd_slave_start_nip(i5_peer_device);

end:
	if (ret != WBDE_OK) {
		wbd_slave_create_start_nip_timer(i5_peer_device);
	}
	WBD_EXIT();
}

/* Cretae a timer to START NIP with Controller/Other Agent. Create timer with random interval so
 * that it does not collide with other repeaters
 */
static void
wbd_slave_create_start_nip_timer(i5_dm_device_type *i5_peer_device)
{
	int ret;
	wbd_info_t *info = wbd_get_ginfo();
	uint32 random_val = 0;
	WBD_ENTER();

	wbd_remove_timers(info->hdl, wbd_slave_start_nip_timer_cb, i5_peer_device);

	RAND_bytes((uint8*)&random_val, sizeof(random_val));
	random_val = random_val % 4;

	WBD_DEBUG("Create start NIP timer with device "MACF" Timeout %u\n",
		ETHERP_TO_MACF(i5_peer_device->DeviceId), random_val);
	ret = wbd_add_timers(info->hdl, i5_peer_device, WBD_SEC_MICROSEC(random_val),
		wbd_slave_start_nip_timer_cb, 0);
	if (ret != WBDE_OK) {
		WBD_WARNING("Interval[%d] Failed to create start NIP timer with device "MACF"\n",
			random_val, ETHERP_TO_MACF(i5_peer_device->DeviceId));
	}

	WBD_EXIT();
	return;
}

/* Process the AgentList Message recieved from the Controller */
static void
wbd_slave_process_agentlist(ieee1905_glist_t *agent_list,
	unsigned char *neighbor_al_mac)
{
	i5_agentlist_t *agentinfo = NULL; /* List node */
	i5_dm_device_type *iter_device = NULL;
	i5_dm_network_topology_type *i5_topology = ieee1905_get_datamodel();
	bool self_enrollee = I5_TOPO_IS_ENR_PROCESS_AGENTLIST(i5_topology);
	WBD_ENTER();

	WBD_INFO("Received AgentList Message from "MACF". Agents_Count[%d] "
		"Agent %s Enrollee,%sProcess it.\n", ETHERP_TO_MACF(neighbor_al_mac),
		agent_list->count, (self_enrollee) ? "is" : "is not",
		(self_enrollee) ? " " : " Do not ");

	/* If Agent is not Enrollee, Do not Process AgentList Msg */
	if (!self_enrollee) {
		goto end;
	}

	/* If Agent is Enrollee, Reset Process AgentList Flag and Process AgentList Msg */
	I5_TOPO_UNSET_ENR_PROCESS_AGENTLIST(i5_topology);

	foreach_iglist_item(agentinfo, i5_agentlist_t, *agent_list) {

		/* Do below, Only for Valid Peer Devices */
		iter_device = agentinfo->pDevice;
		if (!iter_device) {
			WBD_INFO("DPP: Peer Agent["MACF"] not present in device model. Do not "
				"Start Network Introduction Protocol\n",
				ETHERP_TO_MACF(agentinfo->ALID));
			continue;
		}

		if (i5DmDeviceIsSelf(iter_device->DeviceId)) {
			WBD_DEBUG("DPP: Peer Agent["MACF"] is self device. Skip Network "
				"Introduction Protocol with self device\n",
				ETHERP_TO_MACF(agentinfo->ALID));
			continue;
		}

		/* Start NIP with the agent's which supports 1905 security */
		if (agentinfo->SecType != MAP_1905_SEC_ENABLED) {
			WBD_INFO("DPP: Peer Agent["MACF"] Does not support 1905 security. Skip "
				"Network Introduction Protocol\n",
				ETHERP_TO_MACF(agentinfo->ALID));
			continue;
		}

		WBD_INFO("DPP: Start Network Introduction Protocol with Peer Agent["MACF"]\n",
			ETHERP_TO_MACF(iter_device->DeviceId));

		/* Unset flag to indicate NIP has not started with the device */
		I5_DEV_UNSET_NIP_STARTED(iter_device);
		/* Unset flag to indicate NIP has not completed with the device. so that we can
		 * start again
		 */
		I5_DEV_UNSET_NIP_COMPLETED(iter_device);

		/* Create timer to start the NIP */
		wbd_slave_create_start_nip_timer(iter_device);
	}
end:
	WBD_EXIT();
	return;
}

/* Process Chirp Notification Message recieved from controller to clear the DPP onboarding state */
static void
wbd_slave_process_dpp_chirp_notification(i5_dpp_chirp_value_t *dpp_chirp,
	unsigned char *neighbor_al_mac)
{
	wbd_info_t *info = wbd_get_ginfo();
	wbd_dpp_chirp_item_t *dpp_chirp_item;
	WBD_ENTER();

	WBD_INFO("Received Chirp Notification Message from "MACF". Flags[0x%x], "
		"EnrolleMAC["MACF"], Hash Length[%d]\n",
		ETHERP_TO_MACF(neighbor_al_mac), dpp_chirp->flags,
		ETHERP_TO_MACF(dpp_chirp->enrollee_mac), dpp_chirp->hash_len);

	/* If a Proxy Agent receives a Chirp Notification message from the Multi-AP Controller with
	 * one or more DPP Chirp Value TLVs with the Hash Validity set to zero, the Proxy Agent
	 * shall stop comparing the included hash(es) and may discard the corresponding DPP
	 * Authentication Request frame
	 */
	if ((dpp_chirp->flags & I5_DPP_CHIRP_FLAGS_HASH_VALIDITY_ESTABLISH)) {
		goto end;
	}

	dpp_chirp_item = wbd_ds_find_dpp_chirp(info, INVALID_SOCKET,
		NULL, dpp_chirp->hash, dpp_chirp->hash_len);
	if (!dpp_chirp_item) {
		WBD_WARNING("Didn't find DPP chirp item for hash. Hash Length %u\n",
			dpp_chirp->hash_len);
		goto end;
	}

	wbd_ds_free_dpp_chirp_item(info, dpp_chirp_item);

end:
	WBD_EXIT();
	return;
}

/* For DPP onboarding, Proxy Agent needs to keep repeater in proxy agent mode and HOSTAPD in
 * relay mode. whenever HOSTAPD gets any DPP onboarding message, HOSTAPD will relay it to Proxy
 * Agent. This function is to process those connection
 */
void
wbd_slave_process_dpp_tcp_server_rx(bcm_usched_handle *handle, void *arg,
	bcm_usched_fds_entry_t *entry)
{
	wbd_info_t *info = (wbd_info_t*)wbd_get_ginfo();
	int server_fd = entry->fd, client_fd = INVALID_SOCKET;
	int fdbits = 0, ret = WBDE_OK;
	WBD_ENTER();

	WBD_INFO("New Hostapd client socket connection on server socket %d\n", server_fd);

	/* Accept the connection */
	if ((client_fd = wbd_accept_connection(server_fd)) == INVALID_SOCKET) {
		WBD_WARNING("Failed to accept Hostapd client socket connection on server "
			"socket %d, %s\n", server_fd, wbderrorstr(WBDE_COM_FL_ACPT));
		goto end;
	}

	WBD_INFO("Accepted Hostapd client socket %d on server socket %d\n", client_fd, server_fd);

	if (wbd_sock_set_nonblock(client_fd) != 0) {
		WBD_WARNING("Failed to set O_NONBLOCK for Hostapd client socket %d, error: %s\n",
			client_fd, strerror(errno));

		ret = WBDE_SOCK_ERROR;
		goto end;
	}

	/* Read DPP TCP message from Hostapd and process it */
	ret = wbd_receive_and_process_dpp_tcp_data(client_fd, (void*)info, WBD_HAPD_IFACE);
	WBD_ASSERT();

	/* Add the child socket to scheduler, because all the remaining messages will come on this
	 * socket
	 */
	BCM_USCHED_SETFDMASK(fdbits, BCM_USCHED_MASK_READFD);
	ret = bcm_usched_add_fd_schedule(info->hdl, client_fd, fdbits,
		wbd_slave_process_dpp_tcp_client_rx, NULL);
	if (ret != BCM_USCHEDE_OK) {
		WBD_WARNING("Failed to add Hostapd client socket %d to scheduler. Error : %s\n",
			client_fd, bcm_usched_strerror(ret));
		goto end;
	}

end:
	if (ret != WBDE_OK) {
		WBD_INFO("Closing newly created Hostapd client socket %d\n", client_fd);
		wbd_close_socket(&client_fd);
	}
	WBD_EXIT();
	return;
}

/* Got 1905 Encap EAPOL message. Send it to Hostapd */
static void
wbd_ieee1905_encap_1905_eapol_cb(i5_1905_encap_eapol_t *encap_1905_eapol,
	unsigned char *neighbor_al_mac)
{
	wbd_info_t *info = wbd_get_ginfo();
	wbd_eapol_msg_type_t eapol_type;
	WBD_ENTER();

	WBD_INFO("Received 1905 Encap EAPOL Frame from "MACF"\n", ETHERP_TO_MACF(neighbor_al_mac));

	eapol_type = wbd_get_1905_eapol_msg_type(encap_1905_eapol->frame,
		encap_1905_eapol->frame_length);
	if (eapol_type == WBD_EAPOL_MSG_TYPE_UNKNOWN) {
		goto end;
	}

	if ((eapol_type == WBD_EAPOL_MSG_TYPE_M1) || (eapol_type == WBD_EAPOL_MSG_TYPE_M3)) {
		i5_dm_device_type *i5_device;

		/* If it is M1, then close M1 wait timer */
		if ((eapol_type == WBD_EAPOL_MSG_TYPE_M1) &&
			(i5_device = i5DmDeviceFind(neighbor_al_mac))) {
			wbd_remove_timers(info->hdl, wbd_slave_1905_eapol_m1_wait_timer_cb,
				i5_device);
		}
		wbd_hapd_supp_send_map_eapol(&info->supp_ctrl_hdl, neighbor_al_mac,
			encap_1905_eapol);
	} else {
		wbd_hapd_supp_send_map_eapol(&info->hapd_ctrl_hdl, neighbor_al_mac,
			encap_1905_eapol);
	}

end:
	WBD_EXIT();

	return;
}

/* Enrollee Agent Start BSS Configuration with Controller */
static void
wbd_slave_enrollee_start_bss_configuration(i5_dm_device_type *ctrl_device)
{
	i5_dm_network_topology_type *i5_topology = ieee1905_get_datamodel();
	WBD_ENTER();

	WBD_DEBUG("Enrollee Agent["MACDBG"] is sending BSS Config Request Message "
		"to Controller["MACDBG"]\n", MAC2STRDBG(ieee1905_get_al_mac()),
		MAC2STRDBG(ctrl_device->DeviceId));

	/* Enrollee Agent sends BSS Configuration Request Msg to Controller */
	i5MessageBSSConfigurationRequestSend(ctrl_device->psock, ctrl_device->DeviceId);

	/* Enrollee Agent Indicate itself to Process AgentList */
	I5_TOPO_SET_ENR_PROCESS_AGENTLIST(i5_topology);

	WBD_EXIT();
}

/* Slave Send NVRAMs to standalone Hostapd/Supplicant & Reload */
int
wbd_slave_hapd_supp_send_nvrams_and_reload(wbd_info_t *info)
{
	int ret, cmd_sz = WBD_MAX_BUF_2048, nvval_len = 0, is_connector_set = 0;
	char *cmd = NULL, *nvval = NULL;
	uint8 *hex_str = NULL;
	i5_dm_device_type *ctrl_device = i5DmFindController();
	i5_dm_device_type *self_device = i5DmGetSelfDevice();
	WBD_ENTER();

	WBD_INFO("Agent Sending NVRAMs to standalone Hostapd/Supplicant : Start\n");

	cmd = (char *)wbd_malloc(cmd_sz, &ret);
	WBD_ASSERT();

	/* NVRAM Read dpp_connector */
	nvval = blanket_nvram_prefix_safe_get(WBD_HS_MAP_AGENT_PREFIX, NVRAM_DPP_CONNECTOR);
	nvval_len = strlen(nvval);
	is_connector_set = (nvval_len > 0) ? 1 : 0;
	if ((nvval_len <= 0) || (nvval_len > (WBD_MAX_BUF_1024 + WBD_MAX_BUF_512))) {
		WBD_WARNING("NVRAM[%s] Not set or Value too long.\n", NVRAM_DPP_CONNECTOR);
		goto set_dpp_csign;
	}

	/* Send dpp_connector to HAPD */
	snprintf(cmd, cmd_sz, "hostapd_cli -p %s/%s -i map set dpp_connector %s",
		WBD_HAPD_SUPP_CTRL_DIR, WBD_HAPD_AGT_CTRL_IFACE, nvval);
	WBD_INFO("%s\n", cmd);
	system(cmd);

	/* Send dpp_connector to SUPP */
	hex_str = wbd_get_hex_strbuff_from_bytes((uint8 *)nvval,
		nvval_len, &ret);
	WBD_ASSERT();
	snprintf(cmd, cmd_sz, "wpa_cli -p %s/%s set_network 0 dpp_connector \"%s\"",
		WBD_HAPD_SUPP_CTRL_DIR, WBD_SUPP_AGT_CTRL_IFACE, hex_str);
	WBD_INFO("%s\n", cmd);
	system(cmd);
	if (hex_str) {
		free(hex_str);
		hex_str = NULL;
	}

set_dpp_csign:
	/* NVRAM Read dpp_csign */
	nvval = blanket_nvram_prefix_safe_get(WBD_HS_MAP_AGENT_PREFIX, NVRAM_DPP_CSIGN);
	nvval_len = strlen(nvval);
	if ((nvval_len <= 0) || (nvval_len > (WBD_MAX_BUF_1024 + WBD_MAX_BUF_512))) {
		WBD_WARNING("NVRAM[%s] Not set or Value too long.\n", NVRAM_DPP_CSIGN);
		goto set_dpp_netaccesskey;
	}

	/* Set map_ctrl_pkhash NVRAM from the csign key. csign is the configurators public key. */
	wbd_dpp_set_controller_pkhash_nvram(nvval, nvval_len);

	/* Send dpp_csign to HAPD */
	snprintf(cmd, cmd_sz, "hostapd_cli -p %s/%s -i map set dpp_csign %s",
		WBD_HAPD_SUPP_CTRL_DIR, WBD_HAPD_AGT_CTRL_IFACE, nvval);
	WBD_INFO("%s\n", cmd);
	system(cmd);

	/* Send dpp_csign to SUPP */
	snprintf(cmd, cmd_sz, "wpa_cli -p %s/%s set_network 0 dpp_csign \"%s\"",
		WBD_HAPD_SUPP_CTRL_DIR, WBD_SUPP_AGT_CTRL_IFACE, nvval);
	WBD_INFO("%s\n", cmd);
	system(cmd);

set_dpp_netaccesskey:
	/* NVRAM Read dpp_netaccess_key */
	nvval = blanket_nvram_prefix_safe_get(WBD_HS_MAP_AGENT_PREFIX, NVRAM_DPP_NETACCESS_KEY);
	nvval_len = strlen(nvval);
	if ((nvval_len <= 0) || (nvval_len > (WBD_MAX_BUF_1024 + WBD_MAX_BUF_512))) {
		WBD_WARNING("NVRAM[%s] Not set or Value too long.\n", NVRAM_DPP_NETACCESS_KEY);
		goto set_dpp_pp_key;
	}
	/* Send dpp_netaccesskey to HAPD */
	snprintf(cmd, cmd_sz, "hostapd_cli -p %s/%s -i map set dpp_netaccesskey %s",
		WBD_HAPD_SUPP_CTRL_DIR, WBD_HAPD_AGT_CTRL_IFACE, nvval);
	WBD_INFO("%s\n", cmd);
	system(cmd);
	/* Send dpp_netaccesskey to SUPP */
	snprintf(cmd, cmd_sz, "wpa_cli -p %s/%s set_network 0 dpp_netaccesskey \"%s\"",
		WBD_HAPD_SUPP_CTRL_DIR, WBD_SUPP_AGT_CTRL_IFACE, nvval);
	WBD_INFO("%s\n", cmd);
	system(cmd);

set_dpp_pp_key:
	/* NVRAM Read dpp_pp_key */
	nvval = blanket_nvram_prefix_safe_get(WBD_HS_MAP_AGENT_PREFIX, NVRAM_DPP_PP_KEY);
	nvval_len = strlen(nvval);
	if ((nvval_len <= 0) || (nvval_len > (WBD_MAX_BUF_1024 + WBD_MAX_BUF_512))) {
		WBD_WARNING("NVRAM[%s] Not set or Value too long.\n", NVRAM_DPP_PP_KEY);
		goto perform_reload;
	}
	/* Send dpp_netaccesskey to SUPP */
	snprintf(cmd, cmd_sz, "wpa_cli -p %s/%s set_network 0 dpp_pp_key \"%s\"",
		WBD_HAPD_SUPP_CTRL_DIR, WBD_SUPP_AGT_CTRL_IFACE, nvval);
	WBD_INFO("%s\n", cmd);
	system(cmd);

	WBD_INFO("Agent Sending NVRAMs to standalone Hostapd/Supplicant : Success\n");

perform_reload:

	info->wbd_slave->flags |= WBD_BKT_SLV_FLAGS_DPP_ONBOARDED;

	/* Send DISCONNECT command to supplicant or else it will keep on printing msg of
	 * connect and disconnect. we don't want any connect happen on itself
	 */
	wbd_supp_send_wpa_ctrl_command(info, "DISCONNECT", strlen("DISCONNECT"));

	WBD_INFO("Agent Reconfiguring Standalone Supplicant\n");
	snprintf(cmd, cmd_sz, "wpa_cli -p %s/%s save_config",
		WBD_HAPD_SUPP_CTRL_DIR, WBD_SUPP_AGT_CTRL_IFACE);
	WBD_INFO("%s\n", cmd);
	system(cmd);

	snprintf(cmd, cmd_sz, "wpa_cli -p %s/%s reconfigure",
		WBD_HAPD_SUPP_CTRL_DIR, WBD_SUPP_AGT_CTRL_IFACE);
	WBD_INFO("%s\n", cmd);
	system(cmd);

	wbd_hapd_supp_set_own_mac_addr(&info->supp_ctrl_hdl);

	/* Reload standalone Hostapd/Supplicant post NVRAM update */
	WBD_INFO("Agent Reloading Standalone Hostapd\n");
	snprintf(cmd, cmd_sz, "hostapd_cli -p %s/%s reload",
		WBD_HAPD_SUPP_CTRL_DIR, WBD_HAPD_AGT_CTRL_IFACE);
	WBD_INFO("%s\n", cmd);
	system(cmd);

	wbd_hapd_supp_set_own_mac_addr(&info->hapd_ctrl_hdl);

	/* If Enrollee Agent & Controller both support DPP Onboarding &
	 * Enrollee Agent's DPP Connector is set : Start DPP NIP
	 */
	if (ctrl_device && self_device && is_connector_set &&
		wbd_is_start_with_nip(info, ctrl_device, self_device)) {

		/* Start NIP, Create Peer Discovery Req Frame and Send to Driver None */
		wbd_slave_start_m1_or_nip_timer_cb(info->hdl, info);

	}

	ret = WBDE_OK;
end:
	if (cmd) {
		free(cmd);
	}
	WBD_EXIT();
	return ret;
}

/* Process DPP-INTRO control socket event sent from supplicant
 * ex: [<3>DPP-INTRO peer=02:90:4c:32:41:e0 status=0 version=2]
 */
static void
wbd_slave_handle_supp_dpp_intro(wbd_hs_ctrl_t *hs_ctrl)
{
	int ret = -1, status = 0;
	char *pos, *param, *dup_buf = NULL;
	i5_dm_device_type *peer_device;
	i5_dm_network_topology_type *i5_topology = ieee1905_get_datamodel();

	dup_buf = strdup(hs_ctrl->reply_buf);
	WBD_ASSERT_ARG(dup_buf, WBDE_MALLOC_FL);

	param = dup_buf + strlen("DPP-INTRO ") + 3;  /* '<3>' */

	pos = strstr(param, "peer=");
	if (pos && !wbd_ether_atoe(pos + strlen("peer="), &hs_ctrl->mac)) {
		WBD_WARNING("Invalid MAC address: %s\n", pos);
		goto end;
	}

	pos = strstr(param, "status=");
	if (pos) {
		pos += strlen("status=");
		status = atoi(pos);
	}

	/* If the DPP intro is successfull, no need to do anything, else start NIP again */
	if (status == 0) {
		WBD_INFO("DPP intro is successfull with "MACF"\n", ETHER_TO_MACF(hs_ctrl->mac));
		goto end;
	}

	WBD_INFO("DPP intro is failed for "MACF" with status %d\n",
		ETHER_TO_MACF(hs_ctrl->mac), status);

	WBD_SAFE_FIND_I5_DEVICE(peer_device, (unsigned char*)&hs_ctrl->mac, &ret);

	/* Unset flag to indicate NIP has not started with the device */
	I5_DEV_UNSET_NIP_STARTED(peer_device);
	/* Unset flag to indicate NIP is not in progress from supplicant */
	I5_TOPO_UNSET_SUPP_NIP_IN_PROGRESS(i5_topology);

	/* Create timer to start the NIP again */
	wbd_slave_create_start_nip_timer(peer_device);

end:
	if (dup_buf) {
		free(dup_buf);
	}
	WBD_EXIT();
}

/* Slave Handle NetAccess Key config object received from Supplicant */
static void
wbd_slave_handle_dpp_netaccess_key_object(wbd_hs_ctrl_t *hs_ctrl)
{
	wbd_handle_dpp_netaccess_key_object(hs_ctrl);

	/* This is the last event we get for self sign. If the netrole = mapAgent,
	 * Agent should reload the Standalone Supplicant, to start NIP
	 */
	if (hs_ctrl->netrole == WBD_HS_DPP_NETROLE_MAPAGENT) {
		wbd_slave_hapd_supp_send_nvrams_and_reload(g_wbdinfo);
	}
	hs_ctrl->netrole = WBD_HS_DPP_NETROLE_NONE;
	bzero(hs_ctrl->prefix, sizeof(hs_ctrl->prefix));
}

/* Process the events received in the hostapd/wpa-supplicant control interface */
static void
wbd_slave_process_hapd_supp_ctrl_events(wbd_hs_ctrl_t *hs_ctrl)
{
	int ret = WBDE_OK;
	WBD_ENTER();

	if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_UNKNOWN) {
		goto end;
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_EAPOL) {
		wbd_handle_hapd_supp_eapol_frame(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_PTK) {
		wbd_handle_hapd_supp_ptk_gtk(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_GTK) {
		if (!(hs_ctrl->flags & WBD_HS_FLAGS_HAPD)) {
			wbd_handle_hapd_supp_ptk_gtk(hs_ctrl);
		} else {
			WBD_DEBUG("Do not handle GTK from Hostapd at Agent\n");
		}
	} else if ((hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_4WAY_COMPLETE) ||
		(hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_CONNECTED)) {

		i5_dm_device_type *i5_peer_device = NULL;
		i5_peer_device = wbd_handle_hapd_supp_eapol_complete(hs_ctrl);
		WBD_ASSERT_ARG(i5_peer_device, WBDE_INV_ARG);

		/* If Peer = Controller, Enrollee Agent Start BSS Configuration with Controller */
		if (I5_IS_MULTIAP_CONTROLLER(i5_peer_device->flags)) {
			wbd_slave_enrollee_start_bss_configuration(i5_peer_device);
		}

	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_DISCONNECTED) {
		wbd_handle_hapd_supp_cmd_disconnected(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_ACTION) {
		wbd_handle_hapd_supp_action_frame(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_DPP_INTRO) {
		wbd_slave_handle_supp_dpp_intro(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_DPP_CONFOBJ_NETROLE) {
		wbd_handle_dpp_conf_obj_netrole(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_DPP_CONNECTOR) {
		wbd_handle_dpp_connector_object(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_DPP_C_SIGN_KEY) {
		wbd_handle_dpp_csign_object(hs_ctrl);
	} else if (hs_ctrl->hs_cmd_type == WBD_HS_CMD_TYPE_DPP_NET_ACCESS_KEY) {
		wbd_slave_handle_dpp_netaccess_key_object(hs_ctrl);
	}
end:
	WBD_EXIT();
}

/* Initialize Hostapd Supplicant */
static int
wbd_slave_init_hapd_supp(wbd_info_t *info)
{
	int ret = WBDE_OK;
	wbd_hs_ctrl_t *hapd_ctrl_hdl;
	wbd_hs_ctrl_t *supp_ctrl_hdl;
	char cmd[WBD_MAX_BUF_512] = {0};
	WBD_ENTER();

	if (!WBD_IS_DPP_ENABLED(info->flags)) {
		WBD_WARNING("DPP is not enabled\n");
		goto end;
	}

	/* Unset dpp_started NVRAM, in case the AP is restarted during DPP onboarding */
	blanket_nvram_prefix_unset(NULL, NVRAM_DPP_STARTED);

	/* Kill the Hostapd instance if it is already running and remove the control interface */
	ret = wbd_kill_hostapd_supp("hostapd", WBD_AGT_HOSTAPD_FILE, WBD_HAPD_AGT_CTRL_IFACE);
	WBD_ASSERT();

	/* Kill the Supplicant instance if it is already running and remove the control interface */
	ret = wbd_kill_hostapd_supp("wpa_supplicant", WBD_AGT_SUPP_FILE, WBD_SUPP_AGT_CTRL_IFACE);
	WBD_ASSERT();

	/* Create Hostapd Config file */
	ret = wbd_hapd_create_config_file(MAP_MODE_FLAG_AGENT, WBD_AGT_HOSTAPD_FILE,
		WBD_HAPD_AGT_CTRL_IFACE);
	WBD_ASSERT();

	/* Create Supplicant Config file */
	ret = wbd_supp_create_config_file(WBD_AGT_SUPP_FILE, WBD_SUPP_AGT_CTRL_IFACE);
	WBD_ASSERT();

	/* Start Hostapd */
	if (atoi(blanket_nvram_safe_get(MAP_NVRAM_AGT_HAPD_DBG))) {
		snprintf(cmd, sizeof(cmd), "hostapd -dddtK %s &", WBD_AGT_HOSTAPD_FILE);
	} else {
		snprintf(cmd, sizeof(cmd), "hostapd -B %s &", WBD_AGT_HOSTAPD_FILE);
	}
	WBD_INFO("%s\n", cmd);
	system(cmd);

	/* Start Supplicant */
	if (atoi(blanket_nvram_safe_get(MAP_NVRAM_AGT_SUPP_DBG))) {
		snprintf(cmd, sizeof(cmd), "wpa_supplicant -ddddK -D none -ilo -c %s &",
			WBD_AGT_SUPP_FILE);
	} else {
		snprintf(cmd, sizeof(cmd), "wpa_supplicant -D none -ilo -c %s &",
			WBD_AGT_SUPP_FILE);
	}
	WBD_INFO("%s\n", cmd);
	system(cmd);

	/* Give 2 seconds for Hostapd and Supplicant to start */
	sleep(2);

	supp_ctrl_hdl = &info->supp_ctrl_hdl;
	hapd_ctrl_hdl = &info->hapd_ctrl_hdl;
	hapd_ctrl_hdl->flags |= WBD_HS_FLAGS_HAPD;

	/* Create Hostapd and Supplicant WPA Control Handle */
	snprintf(hapd_ctrl_hdl->wpa_ctrl_dir, sizeof(hapd_ctrl_hdl->wpa_ctrl_dir),
		"%s/%s/map", WBD_HAPD_SUPP_CTRL_DIR, WBD_HAPD_AGT_CTRL_IFACE);

	snprintf(supp_ctrl_hdl->wpa_ctrl_dir, sizeof(supp_ctrl_hdl->wpa_ctrl_dir),
		"%s/%s/lo", WBD_HAPD_SUPP_CTRL_DIR, WBD_SUPP_AGT_CTRL_IFACE);

	WBD_INFO("Hostapd WPA Control Directory %s Supplicant WPA Control Directory %s\n",
		hapd_ctrl_hdl->wpa_ctrl_dir, supp_ctrl_hdl->wpa_ctrl_dir);

	ret = wbd_create_wpa_control_handle(info, hapd_ctrl_hdl,
		wbd_process_hapd_supp_ctrl_evt_fd_cb);
	WBD_ASSERT();
	hapd_ctrl_hdl->hs_ctrl_events_handler = wbd_slave_process_hapd_supp_ctrl_events;

	ret = wbd_create_wpa_control_handle(info, supp_ctrl_hdl,
		wbd_process_hapd_supp_ctrl_evt_fd_cb);
	WBD_ASSERT();
	supp_ctrl_hdl->hs_ctrl_events_handler = wbd_slave_process_hapd_supp_ctrl_events;

	/* Send DISCONNECT command to supplicant or else it will keep on printing message of
	 * connect and disconnect. we don't want any connect happen on itself
	 */
	wbd_supp_send_wpa_ctrl_command(info, "DISCONNECT", strlen("DISCONNECT"));

	/* Generate Bootstrap for Standalone Supplicant and Save Own Chirp */
	wbd_supp_bootstrap_gen_and_save_own_chirp(supp_ctrl_hdl);

end:
	WBD_EXIT();
	return ret;
}

/* Initialize the slave module */
static int
wbd_init_slave(wbd_info_t *info)
{
	int ret = WBDE_OK;
	WBD_ENTER();

#ifdef PLC_WBD
	/* Init PLC interface */
	wbd_plc_init(&info->plc_info);
#endif /* PLC_WBD */

	/* Read backhual NVRAM config */
	wbd_retrieve_backhaul_nvram_config(&info->wbd_slave->metric_policy_bh);
	blanket_nvram_prefix_set(NULL, NVRAM_MAP_AGENT_CONFIGURED, "0");

	/* Read blanket slave NVRAM config */
	wbd_read_blanket_slave_nvrams(info->wbd_slave);

	/* Fm driver, Fill Slave's Interface info to local ds */
	ret = wbd_slave_fill_interface_info(info);
	WBD_ASSERT_MSG("Failed to get interface info... Aborting...\n");

	/* Try to open the server FD */
	info->server_fd = wbd_try_open_server_fd(EAPD_WKSP_WBD_TCP_SLAVE_PORT, &ret);
	WBD_ASSERT_MSG("Failed to create server socket\n");

	/* Try to open the server FD for CLI */
	info->cli_server_fd = wbd_try_open_server_fd(EAPD_WKSP_WBD_TCP_SLAVECLI_PORT, &ret);
	WBD_ASSERT_MSG("Failed to create CLI socket\n");

	/* On all the agents if it is onboarded, create a server to recieve DPP TCP message from
	 * Hostapd
	 */
	if (atoi(blanket_nvram_safe_get(NVRAM_MAP_ONBOARDED))) {

		info->wbd_slave->dpp_server_fd = wbd_dpp_create_server(info->hostapd_dpp_tcp_port);
		if (info->wbd_slave->dpp_server_fd != INVALID_SOCKET) {
			ret = wbd_add_fd_to_schedule(info->hdl,
				info->wbd_slave->dpp_server_fd, info,
				wbd_slave_process_dpp_tcp_server_rx);
			WBD_ASSERT();
		}
	}

	/* Try to open the server FD for QMD IPC */
	info->qmd_ipc_fd = INVALID_SOCKET;
	info->qmd_ipc_fd = wbd_try_open_server_fd(EAPD_WKSP_WBD_IPC_FM_QMD_PORT, &ret);
	WBD_ASSERT_MSG("Failed to create server socket for IPC from QMD\n");
	ret = wbd_add_fd_to_schedule(info->hdl, info->qmd_ipc_fd,
		info, wbd_slave_process_qmd_ipc_fd_cb);
	WBD_ASSERT();

	/* Initialize the communication module for slave */
	ret = wbd_init_slave_com_handle(info);
	WBD_ASSERT();

	wbd_slave_init_all_slave_items(TRUE);

end:
	WBD_EXIT();
	return ret;
}
/* Get WiFi6 MCS Capabilities from bss_info */
static int
wbd_get_wifi6_cap(char *ifname, wl_bss_info_t *in_bi, ieee1905_wifi6_caps_type *out_wifi6_caps,
	uint8 mapflags)
{
	int ret = WBDE_OK;
	wl_bss_info_v109_1_t *bi;
	int  bfr_cap = 0, bfe_cap = 0, mu_features = 0;
	int he_features = 0, rts = 0;
	int twt_req = 0, twt_resp = 0;
	uint8 mcslen = 0, no_roles = 0;
	max_clients_t *mu = NULL;
	wl_mbssid_t *cfg = NULL;
	WBD_ENTER();

	bzero(out_wifi6_caps, sizeof(*out_wifi6_caps));

	/* Validate arg */
	WBD_ASSERT_ARG(out_wifi6_caps, WBDE_INV_ARG);

	mu = (max_clients_t *)wbd_malloc(sizeof(*mu), &ret);
	WBD_ASSERT();

	cfg = (wl_mbssid_t *)wbd_malloc(sizeof(*cfg), &ret);
	WBD_ASSERT();

	/* If bss_info is not passed extract it, else use the given bss_info */
	if (!in_bi) {
		/* Extract BSS Info for this Interface */
		ret = blanket_get_bss_info(ifname, (wl_bss_info_t **)&bi);
		WBD_ASSERT();
	} else {
		bi = (wl_bss_info_v109_1_t *)in_bi;
	}

	/* set Role flags caps
	 * bit 7-6 - Agent Role
	 *   0  - support  AP
	 *   1	- support STA
	 * bit 5   - HE 160 support
	 * bit 4   - HE 80+80 support
	 * bit 3-0 - Length of MCS NSS
	 */
	mcslen += 4;

	/* Set 160MHz and 80p80MHz bits if valid respective mcs maps are present */
	if ((bi->he_sup_bw160_tx_mcs != 0xffff) || (bi->he_sup_bw160_rx_mcs != 0xffff)) {
		out_wifi6_caps->Roleflag  |= IEEE1905_AP_WiFi6CAP_160MHZ;
		mcslen += 4;
	}

	if ((bi->he_sup_bw80p80_tx_mcs != 0xffff) || (bi->he_sup_bw80p80_rx_mcs != 0xffff)) {
		out_wifi6_caps->Roleflag |= IEEE1905_AP_WiFi6CAP_80P80MHZ;
		mcslen += 4;
	}
	out_wifi6_caps->Roleflag  |= mcslen;

	/* For AP interface fill AP agent role specific info */
	out_wifi6_caps->Roleflag |= IEEE1905_AP_WiFi6CAP_AP_AGENTROLE;
	no_roles++;

	/* If its STA interface fill STA agent role specific info */
	if (I5_IS_BSS_STA(mapflags)) {
		out_wifi6_caps->Roleflag |= IEEE1905_AP_WiFi6CAP_BSTA_AGENTROLE;
		no_roles++;
	}
	out_wifi6_caps->Noroles = no_roles;

	/* HE Support Flags Caps
	 * 7	SU Beamformer Capable
	 * 6	SU Beamformee Capable
	 * 5	MU Beamformer status Capable
	 * 4	SU Beamformee STS LESS 80 Capable
	 * 3	SU Beamformee STS Greater 80 Capable
	 * 2    UL MU-MIMO
	 * 1    UL OFDMA
	 * 0    DL OFDMA
	 */
	/* Get bfr Cap */
	(void)blanket_get_bfr_cap(ifname, &bfr_cap);
	if (bfr_cap & TXBF_HE_SU_BFR_CAP) {
		out_wifi6_caps->HESupportflag |= IEEE1905_AP_WiFi6CAP_SU_BEAMFMR;
	}

	/* Get bfe Cap */
	(void)blanket_get_bfe_cap(ifname, &bfe_cap);
	if (bfe_cap & TXBF_HE_SU_BFE_CAP) {
		out_wifi6_caps->HESupportflag |= IEEE1905_AP_WiFi6CAP_SU_BEAMFME;
	}

	/* Get MU Features */
	if (bfr_cap & TXBF_HE_MU_BFR_CAP) {
		out_wifi6_caps->HESupportflag |= IEEE1905_AP_WiFi6CAP_MU_BEAMFMR_STS;
	}

	(void)blanket_get_cmd_he_features(ifname, &he_features, WL_HE_CMD_BFE_STS_SUPPORT);
	if (he_features) {
		out_wifi6_caps->HESupportflag |= IEEE1905_AP_WiFi6CAP_BEAMFME_LT_80;
	}

	(void)blanket_get_cmd_he_features(ifname, &he_features, WL_HE_CMD_BFE_STS_BW160_SUPPORT);
	if (he_features) {
		out_wifi6_caps->HESupportflag |= IEEE1905_AP_WiFi6CAP_BEAMFME_GT_80;
	}

	/* Get MU Features */
	(void)blanket_get_mu_features(ifname, &mu_features);
	if (mu_features) {
		out_wifi6_caps->HESupportflag |= IEEE1905_AP_WiFi6CAP_UL_MUMIMO;
	}

	(void)blanket_get_cmd_he_features(ifname, &he_features, WL_HE_CMD_FEATURES);
	if (he_features & WL_HE_FEATURES_ULOMU) {
		out_wifi6_caps->HESupportflag |= IEEE1905_AP_WiFi6CAP_UL_OFDMA;
	}
	if (he_features & WL_HE_FEATURES_DLOMU) {
		out_wifi6_caps->HESupportflag |= IEEE1905_AP_WiFi6CAP_DL_OFDMA;
	}

	/* Max number of users supported per DL MU-MIMO TX in an AP role */
	/* MIMO Max user Flags Caps
	 * bit 7-4   Max DL MU-MIMO TX
	 * bit 3-0   Max UL MU-MIMO RX
	 */
	(void)blanket_get_ofdma(ifname, mu);
	if (mu->dlmmu) {
		out_wifi6_caps->MIMOMaxUserflag |= mu->dlmmu;
	}

	/* Max number of users supported per DL OFDMA TX in an AP role */
	if (mu->dlofdma) {
		out_wifi6_caps->DLOFDMATX |= mu->dlofdma;
	}

	/* Max number of users supported per UL OFDMA RX in an AP role */
	if (mu->ulofdma) {
		out_wifi6_caps->ULOFDMARX |= mu->ulofdma;
	}

	/* General Flags Caps
	 * 7   RTS
	 * 6   MU RTS
	 * 5   Multi-BSSID
	 * 4   MU EDCA
	 * 3   TWT Requester
	 * 2   TWT Responder
	 * 1   Spatial Reuse
	 * 0   Anticipated channel usage(ACU)
	 */
	(void)blanket_get_rts_cap(ifname, &rts);
	if (rts) {
	  out_wifi6_caps->Generalflags |= IEEE1905_AP_WiFi6CAP_RTS;
	}
	out_wifi6_caps->Generalflags |= IEEE1905_AP_WiFi6CAP_MU_RTS;

	(void)blanket_get_mbssid(ifname, cfg);
	if (cfg->status) {
		out_wifi6_caps->Generalflags |= IEEE1905_AP_WiFi6CAP_MU_BSSID;
	}

	(void)blanket_get_cmd_he_features(ifname, &he_features, WL_HE_CMD_MUEDCA_SUPPORT);
	if (he_features) {
		out_wifi6_caps->Generalflags |= IEEE1905_AP_WiFi6CAP_MU_EDCA;
	}

	(void)blanket_get_twt_req_cap(ifname, &twt_req);
	if (twt_req) {
		out_wifi6_caps->Generalflags |= IEEE1905_AP_WiFi6CAP_TWT_REQUESTER;
	}

	(void)blanket_get_twt_resp_cap(ifname, &twt_resp);
	if (twt_resp) {
		out_wifi6_caps->Generalflags |= IEEE1905_AP_WiFi6CAP_TWT_RESPONDER;
	}

	(void)blanket_get_cmd_he_features(ifname, &he_features, WL_HE_CMD_SR_SUPPORT);
	if (he_features) {
		out_wifi6_caps->Generalflags |= IEEE1905_AP_WiFi6CAP_SPATIAL_REUSE;
	}

	/* Fill the he tx/rx mcs map. */
	out_wifi6_caps->TxBW80MCSMap = dtoh16(bi->he_sup_bw80_tx_mcs);
	out_wifi6_caps->RxBW80MCSMap = dtoh16(bi->he_sup_bw80_rx_mcs);

	if ((bi->he_sup_bw160_tx_mcs != 0xffff) || (bi->he_sup_bw160_rx_mcs != 0xffff)) {
		out_wifi6_caps->TxBW160MCSMap = dtoh16(bi->he_sup_bw160_tx_mcs);
		out_wifi6_caps->RxBW160MCSMap = dtoh16(bi->he_sup_bw160_rx_mcs);
	}

	if ((bi->he_sup_bw80p80_tx_mcs != 0xffff) || (bi->he_sup_bw80p80_rx_mcs != 0xffff)) {
		out_wifi6_caps->TxBW80p80MCSMap = dtoh16(bi->he_sup_bw80p80_tx_mcs);
		out_wifi6_caps->RxBW80p80MCSMap = dtoh16(bi->he_sup_bw80p80_rx_mcs);
	}

	out_wifi6_caps->Valid = 1;

end:
	if (mu) {
		free(mu);
		mu = NULL;
	}
	if (cfg) {
		free(cfg);
		cfg = NULL;
	}
	WBD_EXIT();
	return ret;
}

/* Callback from IEEE 1905 module to get interface info */
static int
wbd_slave_get_interface_info_cb(char *ifname, ieee1905_ifr_info *info)
{
	int ret = WBDE_OK;
	char prefix[IFNAMSIZ];
	wl_bss_info_t *bss_info;
	chanspec_t chanspec;
	wl_mlo_scb_info_t msi;
	WBD_ENTER();

	bzero(&info->ap_caps, sizeof(info->ap_caps));

	/* Get Prefix from OS specific interface name */
	blanket_get_interface_prefix(ifname, prefix, sizeof(prefix));
	info->mapFlags = wbd_get_map_flags(prefix);

	/* Check interface (for valid BRCM wl interface) */
	(void)blanket_probe(ifname);

	blanket_get_chanspec(ifname, &chanspec);
	info->chanspec = (unsigned short)chanspec;

	/* If its STA interface get the BSSID to fill in the media specific info */
	if (I5_IS_BSS_STA(info->mapFlags)) {
		blanket_get_bssid(ifname, (struct ether_addr*)info->bssid);
		/* Avoid error logs when getting peer mld mac when not connected */
		if (!ETHER_ISNULLADDR((struct ether_addr*)info->bssid)) {
			blanket_get_peer_mld_mac(ifname, (struct ether_addr *)info->bssid,
				(struct ether_addr*)info->bsta_peer_mld);
			/* In MLO assoc get assoc_link_bitmap to find the number of links joined */
			bzero(&msi, sizeof(msi));
			ret = blanket_get_mlo_scb(ifname, (struct ether_addr*)info->bsta_peer_mld,
				&msi);
			if (ret == WBDE_OK) {
				info->assoc_link_bitmap = msi.assoc_linkid_bmp;
			}
		}
	}

	(void)blanket_get_ap_mld(ifname, (struct ether_addr*)info->self_mld_addr);

	/* Get BSS Info */
	ret = blanket_get_bss_info(ifname, &bss_info);
	WBD_ASSERT();

	/* Get HT capabilities */
	(void)blanket_get_ht_cap(ifname, bss_info, &info->ap_caps.HTCaps);

	/* Get VHT capabilities */
	(void)blanket_get_vht_cap(ifname, bss_info, &info->ap_caps.VHTCaps);

	/* Get HE capabilities */
	(void)blanket_get_he_cap(ifname, bss_info, &info->ap_caps.HECaps);

	/* Get WiFi6 capabilities */
	wbd_get_wifi6_cap(ifname, bss_info, &info->ap_caps.WiFi6Caps, info->mapFlags);

	/* Fill radio capability list */
	(void)blanket_get_radio_cap(ifname, &info->ap_caps.RadioCaps);

	/* Fill Channel Scan capability list */
	(void)blanket_get_channel_scan_cap(ifname, &info->ap_caps.ChScanCaps);

	/* Get EHT capabilities and EHT Operation */
	(void)blanket_get_eht_cap(ifname, bss_info, info->chanspec,
		&info->ap_caps.EHTCaps, &info->ap_caps.EHTOp);

end:
	WBD_EXIT();
	return ret;
}

/* Exit the slave module */
static void
wbd_exit_slave(wbd_info_t *info)
{
	int ret = WBDE_OK;
	WBD_ENTER();

	BCM_REFERENCE(ret);

	/* Set flag to mark it as application is closing. This has to be set before calling
	 * ieee1905_deinit. Because we block backhual and fronthaul BSS if the controller device
	 * is removed based on this flag. And device removal happens from ieee1905_deinit.
	 */
	if (info) {
		info->flags |= WBD_INFO_FLAGS_CLOSING_APP;
	}

	ieee1905_deinit();

	/* Set agent configured NVRAM to 0 */
	blanket_nvram_prefix_set(NULL, NVRAM_MAP_AGENT_CONFIGURED, "0");

	WBD_ASSERT_ARG(info, WBDE_INV_ARG);

	wbd_ds_blanket_slave_cleanup(info);
	wbd_com_deinit(info->com_cli_hdl);
	wbd_com_deinit(info->com_serv_hdl);
	wbd_info_cleanup(info);
	g_wbdinfo = NULL;
	ieee1905_free_lanifnames_list();

end:
	WBD_EXIT();
}

/* Signal handler to display tty output. */
void
wbd_slave_tty_hdlr(int sig)
{
	BCM_REFERENCE(sig);

	wbd_tty_hdlr(WBD_SLAVE_FILE_TTY);
}

/* Signal handler. It will stop the scheduler.
 * This causes a return from the scheduler in the main loop, which will
 * cleanup up any resources from the application and exit.
 */
void
wbd_signal_hdlr(int sig)
{
	WBD_ERROR("Signal : %d WBD Slave going to shutdown\n", sig);
	bcm_usched_stop(g_wbdinfo->hdl);
}

/* Callback from IEEE 1905 module when the agent gets STEER request */
static void
wbd_ieee1905_steer_request_cb(ieee1905_steer_req *steer_req)
{
	wbd_slave_process_map_steer_request_cb(g_wbdinfo, steer_req);
}

/* Callback from IEEE 1905 module when the agent gets block/unblock STA request */
static void
wbd_ieee1905_block_unblock_sta_request_cb(ieee1905_block_unblock_sta *block_unblock_sta)
{
	wbd_slave_process_map_block_unblock_sta_request_cb(g_wbdinfo, block_unblock_sta);
}

/* Callback from IEEE 1905 module to prepare channel preference report */
static void
wbd_ieee1905_prepare_channel_pref_cb(i5_dm_interface_type *i5_intf,
	ieee1905_chan_pref_rc_map_array *cp)
{
	wbd_slave_prepare_local_channel_preference(i5_intf, cp);
}

/* Agent Update Non-operable Channels of an interface */
static void
wbd_ieee1905_nonoperable_channel_update(i5_dm_device_type *i5_device, i5_dm_interface_type *i5_ifr,
	ieee1905_chan_pref_rc_map_array *cp)
{
	wbd_ifr_item_t *ifr_vndr_data = NULL;

	/* Check if, Map Agent need to Report Preference = 0 as Non-operable to ACSD ? */
	if (!WBD_IS_EXCL_PREF0_CH((g_wbdinfo->wbd_slave->flags))) {
		return; /* If not, skip */
	}

	ifr_vndr_data = (wbd_ifr_item_t*)i5_ifr->vndr_data;
	if (!ifr_vndr_data) {
		WBD_WARNING("IFR["MACDBG"] Vendor Data not found\n",
			MAC2STRDBG(i5_ifr->InterfaceId));
		return;
	}
	WBD_INFO("IFR["MACDBG"] Updating DYNAMIC Non-operable Channels of an interface.\n",
		MAC2STRDBG(i5_ifr->InterfaceId));

	/* Update Non-operable Chanspec List of an interface */
	blanket_update_dynamic_nonoperable_chanspec_list(i5_ifr->band, i5_ifr->ifname,
		cp, &ifr_vndr_data->pref0_exclude_chlist);

	/* Send Consolidated Exclude list to ACSD (filled/empty list to set/reset) */
	wbd_slave_process_nonoperable_channel_update(i5_ifr);
}

/* Callback from IEEE 1905 module when the agent gets channel Selection request */
static void
wbd_ieee1905_recv_chan_selection_request_cb(i5_dm_device_type *i5_device,
	i5_dm_interface_type *pdmif, ieee1905_chan_pref_rc_map_array *cp,
	unsigned char rclass_local_count, ieee1905_chan_pref_rc_map *local_chan_pref)
{
	if (!i5_device || !pdmif) {
		return;
	}

	WBD_INFO("IFR["MACDBG"] Received Channel Selection Request from Controller.\n",
		MAC2STRDBG(pdmif->InterfaceId));

	wbd_ieee1905_nonoperable_channel_update(i5_device, pdmif, cp);

	wbd_slave_process_chan_selection_request_cb(g_wbdinfo, i5_device, pdmif, cp,
		rclass_local_count, local_chan_pref);
}
/* Callback from IEEE 1905 module when the agent gets channel Selection request */
static void
wbd_ieee1905_send_opchannel_report_cb(void)
{
	wbd_slave_send_opchannel_reports();
}

/* Callback from IEEE 1905 module when the agent gets Tx power limit */
static void
wbd_ieee1905_set_tx_power_limit_cb(char *ifname, unsigned char tx_power_limit)
{
	wbd_slave_process_set_tx_power_limit_cb(g_wbdinfo, ifname, tx_power_limit);
}

/* Callback from IEEE 1905 module to get the backhual link metric */
static int
wbd_ieee1905_get_backhaul_link_metric_cb(char *ifname, unsigned char *interface_mac,
	ieee1905_backhaul_link_metric *metric)
{
	return (wbd_slave_process_get_backhaul_link_metric_cb(g_wbdinfo, ifname,
		interface_mac, metric));
}

/* Callback from IEEE 1905 module to get the interface metrics */
static int
wbd_ieee1905_get_interface_metric_cb(char *ifname, unsigned char *ifr_mac,
	ieee1905_interface_metric *metric)
{
	WBD_DEBUG("Received callback: Ifname[%s] Interface["MACDBG"] Interface Metrics\n",
		ifname, MAC2STRDBG(ifr_mac));
	return (wbd_slave_process_get_interface_metric_cb(g_wbdinfo, ifname, ifr_mac, metric));
}

/* Callback from IEEE 1905 module to get the AP metrics */
static int
wbd_ieee1905_get_ap_metric_cb(char *ifname, unsigned char *bssid, ieee1905_ap_metric *metric)
{
	WBD_DEBUG("Received callback: Ifname[%s] BSS["MACDBG"] AP Metrics\n",
		ifname, MAC2STRDBG(bssid));
	return (wbd_slave_process_get_ap_metric_cb(g_wbdinfo, ifname, bssid, metric));
}

/* Callback from IEEE 1905 module to get the associated STA link metrics and STA traffic stats.
 * ifname can be NULL.
 */
static int
wbd_ieee1905_get_assoc_sta_metric_cb(char *ifname, unsigned char *bssid, i5_dm_clients_type *i5_sta,
	ieee1905_sta_link_metric *metric, ieee1905_sta_traffic_stats *traffic_stats,
	ieee1905_wifi6_sta_status *wifi6_sta_status, ieee1905_vendor_data *out_vndr_tlv)
{
	WBD_DEBUG("Received callback: Ifname[%s] BSS["MACDBG"] STA["MACDBG"] Assoc STA Metrics\n",
		(ifname ? ifname : "NULL"), MAC2STRDBG(bssid), MAC2STRDBG(i5_sta->mac));
	return (wbd_slave_process_get_assoc_sta_metric(ifname, bssid, i5_sta,
		metric, traffic_stats, wifi6_sta_status, out_vndr_tlv));
}

/* Callback from IEEE 1905 module to get the un associated STA link metrics */
static int
wbd_ieee1905_get_unassoc_sta_metric_cb(ieee1905_unassoc_sta_link_metric_query *query)
{
	return (wbd_slave_process_get_unassoc_sta_metric_cb(g_wbdinfo, query));
}

/* Callback from IEEE 1905 module to init the device */
static void
wbd_ieee1905_device_init_cb(i5_dm_device_type *i5_device)
{
	i5_dm_device_type *self_device = i5DmGetSelfDevice();
	char *str;
	WBD_ENTER();

	/* Do below, Only for Self Device */
	if (eacmp(self_device->DeviceId, i5_device->DeviceId) != 0) {
		return;
	}

	WBD_DEBUG("Received callback: Device["MACDBG"] got added\n",
		MAC2STRDBG(i5_device->DeviceId));

	wbd_ds_device_init(i5_device);

	/* Configure Device Inventory Information (EasyMesh R3 17.2.76) */
	i5_dm_dev_inventory_t *dev_invt = &i5_device->dev_invt;

	/* Serial Number */
	str = blanket_nvram_safe_get(WBD_NVRAM_DEV_INVT_SN);
	if (!strlen(str)) {
		WBDSTRNCPY(dev_invt->dev_invt_sn, "Unknown Serial Num",
			sizeof(dev_invt->dev_invt_sn));
	} else {
		WBDSTRNCPY(dev_invt->dev_invt_sn, str, sizeof(dev_invt->dev_invt_sn));
	}
	/* Software Version */
	str = blanket_nvram_safe_get(WBD_NVRAM_DEV_INVT_SW);
	if (!strlen(str)) {
		WBDSTRNCPY(dev_invt->dev_invt_sw, "Unknown Software Ver",
			sizeof(dev_invt->dev_invt_sw));
	} else {
		WBDSTRNCPY(dev_invt->dev_invt_sw, str, sizeof(dev_invt->dev_invt_sw));
	}
	/* Execution Environment */
	str = blanket_nvram_safe_get(WBD_NVRAM_DEV_INVT_OS);
	if (!strlen(str)) {
		WBDSTRNCPY(dev_invt->dev_invt_os, "Unknown Execution Env",
			sizeof(dev_invt->dev_invt_os));
	} else {
		WBDSTRNCPY(dev_invt->dev_invt_os, str, sizeof(dev_invt->dev_invt_os));
	}
	WBD_INFO("Configure Device Inventory Information "
		"S/N: %s(%zu), SW Ver: %s(%zu), OS Ver: %s(%zu)\n",
		dev_invt->dev_invt_sn, strlen(dev_invt->dev_invt_sn),
		dev_invt->dev_invt_sw, strlen(dev_invt->dev_invt_sw),
		dev_invt->dev_invt_os, strlen(dev_invt->dev_invt_os));

	WBD_EXIT();
}

/* Callback from IEEE 1905 module to update the device */
static void
wbd_ieee1905_device_update_cb(i5_dm_device_type *i5_device)
{
	i5_dm_device_type *self_device = i5DmGetSelfDevice();
	WBD_ENTER();

	WBD_DEBUG("Received callback: Device["MACDBG"] got updated\n",
		MAC2STRDBG(i5_device->DeviceId));

#ifdef BCM_APPEVENTD
	/* If Device is AGENT & NOT SelfDevice, Report New Agent got Added */
	if (I5_IS_MULTIAP_AGENT(i5_device->flags) &&
		(eacmp(self_device->DeviceId, i5_device->DeviceId) != 0)) {
		wbd_appevetd_agent_status_changed(APP_E_WBD_SLAVE_AGENT_STATUS_CHANGED,
			(struct ether_addr*)i5_device->DeviceId, MAP_AGENT_ADDED);
	}
#endif	/* BCM_APPEVENTD */

	WBD_EXIT();
}

/* Callback from IEEE 1905 module to deinit the device */
static void
wbd_ieee1905_device_deinit_cb(i5_dm_device_type *i5_device)
{
	i5_dm_device_type *self_device = i5DmGetSelfDevice();
	wbd_best_bsta_ident_info_t *bsta_info;
	i5_dm_interface_type *bh_sta_ifr;
	bool is_bhsta_steer_success = FALSE;
	WBD_ENTER();

	WBD_DEBUG("Received callback: Device["MACDBG"] %s got removed\n",
		MAC2STRDBG(i5_device->DeviceId),
		I5_IS_MULTIAP_CONTROLLER(i5_device->flags) ? "Controller" : "Agent");

#ifdef BCM_APPEVENTD
	/* If Device is AGENT, Report Existing Agent got Removed */
	if (I5_IS_MULTIAP_AGENT(i5_device->flags) &&
		(eacmp(self_device->DeviceId, i5_device->DeviceId) != 0)) {
		wbd_appevetd_agent_status_changed(APP_E_WBD_SLAVE_AGENT_STATUS_CHANGED,
			(struct ether_addr*)i5_device->DeviceId, MAP_AGENT_REMOVED);
	}
#endif	/* BCM_APPEVENTD */

	wbd_remove_timers(wbd_get_ginfo()->hdl, wbd_slave_start_nip_timer_cb,
		i5_device);

	if (wbd_remove_timers(wbd_get_ginfo()->hdl,
		wbd_slave_nip_response_wait_timer_cb, i5_device)
		== WBDE_OK) {
		I5_TOPO_UNSET_SUPP_NIP_IN_PROGRESS(ieee1905_get_datamodel());
	}
	if (wbd_remove_timers(wbd_get_ginfo()->hdl,
		wbd_slave_1905_eapol_m1_wait_timer_cb, i5_device)
		== WBDE_OK) {
		I5_TOPO_UNSET_SUPP_NIP_IN_PROGRESS(ieee1905_get_datamodel());
	}
#ifdef BCM_APPEVENTD
	if ((I5_DEV_IS_CTRL_FOUND_EVENT_RAISED(self_device)) && (i5_device ==
		i5DmFindController())) {
		/* Device got removed from Mesh network */
		wbd_appevetd_controller_status_changed(APP_E_WBD_SLAVE_CONTROLLER_STATUS_CHANGED,
			(struct ether_addr*)i5_device->DeviceId, MAP_CONTROLLER_REMOVED);
		self_device->dev_flags &= ~I5_DEV_FLAG_CTRL_FOUND_EVENT_RAISED;
	}
#endif	/* BCM_APPEVENTD */

	/* If the device being removed is controller and the self device is not the agent
	 * running on the controller and not upstream AP and the device is getting removed when the
	 * application is not closing, then only disable the backhaul BSS.
	 * In case of backhaul steering if controller gets removed as part of backhaul sta roaming,
	 * do not disable fronthaul and backhaul bss in case backhaul steering was successful.
	 */
	if (!WBD_CLOSING_APP(g_wbdinfo->flags) && !I5_IS_CTRLAGENT(self_device->flags) &&
			!WBD_UAP_ENAB(g_wbdinfo->flags) && (i5_device == i5DmFindController())) {
		bsta_info = &wbd_get_ginfo()->wbd_slave->best_bsta_info;
		bh_sta_ifr = i5DmInterfaceFind(self_device, bsta_info->bh_steer_sta);
		if (bh_sta_ifr) {
			struct ether_addr cur_bssid = {0}, peer_mld = ether_null;

			if (wbd_slave_bsta_time_since_associated(bh_sta_ifr->ifname, &cur_bssid,
				&peer_mld) &&
				((!eacmp(&cur_bssid, &bsta_info->bh_steer_bssid)) ||
				(!eacmp(&peer_mld, &bsta_info->bh_steer_bssid)))) {
				is_bhsta_steer_success = TRUE;
			}
		}
		WBD_ERROR("Controller device "MACDBG" removed, %s\n",
			MAC2STRDBG(i5_device->DeviceId),
			is_bhsta_steer_success ? "Due to backhaul steering hence not blocking "
			"Fronthaul and Backhaul bss" : "Blocking Fronthaul and Backhaul BSS");
		if (!is_bhsta_steer_success) {
			wbd_slave_block_unblock_backhaul_sta_assoc(0);
			/* Bring down all the fronthaul BSS if it is up */
			wbd_blanket_util_enable_disable_all_bss(0,
				IEEE1905_MAP_FLAG_FRONTHAUL);
			/* If the controller is not reachable, switch WPS to bSTA as enrollee. */
			blanket_nvram_prefix_set(NULL, NVRAM_WPS_ON_STA, "1");
		}
		wbd_slave_create_dpp_reconfig_watchdog_timer(wbd_get_ginfo());
	}

	WBD_EXIT();
}

/* Callback from IEEE 1905 module to init the interface on device */
static void
wbd_ieee1905_interface_init_cb(i5_dm_interface_type *i5_ifr)
{
	i5_dm_device_type *i5_device;
	char *str;

	if (!i5_ifr) {
		return;
	}

	/* If not self device, dont init */
	i5_device = (i5_dm_device_type*)WBD_I5LL_PARENT(i5_ifr);
	if (!i5DmDeviceIsSelf(i5_device->DeviceId)) {
		return;
	}

	wbd_ds_interface_init(i5_ifr);

	i5_ifr->mapFlags = wbd_get_map_flags(i5_ifr->prefix);
	i5_ifr->unit = blanket_get_config_val_int(i5_ifr->prefix, NVRAM_UNIT, -1);

	/* Set Device Inventory (EasyMesh R3 17.2.76) */
	/* Interface Chipset Information */
	str = blanket_nvram_prefix_safe_get(i5_ifr->prefix, WBD_NVRAM_DEV_INVT_IFCI);
	if (!strlen(str)) {
		WBDSTRNCPY(i5_ifr->dev_invt_ifci, "BCM43xx", sizeof(i5_ifr->dev_invt_ifci));
	} else {
		WBDSTRNCPY(i5_ifr->dev_invt_ifci, str, sizeof(i5_ifr->dev_invt_ifci));
	}
	WBD_INFO("Configure Device Inventory Information "
		"IF(%s) unit(%d) Chipset Info: %s(%zu) mapFlags (0x%x)\n", i5_ifr->prefix,
		i5_ifr->unit, i5_ifr->dev_invt_ifci, strlen(i5_ifr->dev_invt_ifci),
		i5_ifr->mapFlags);
}

/* Callback from IEEE 1905 module to deinit the interface on device */
static void
wbd_ieee1905_interface_deinit_cb(i5_dm_interface_type *i5_ifr)
{
	wbd_ds_interface_deinit(i5_ifr);
}

/* Callback from IEEE 1905 module to init the BSS on interface */
static void
wbd_ieee1905_bss_init_cb(i5_dm_bss_type *pbss)
{
	wbd_ds_bss_init(pbss);

	/* Update Multiple BSSID Set and Transmitted BSSID flags for the bss */
	(void)wbd_slave_update_mbssid_transmitted_bssid_flags(pbss);

	/* Add static neighbor list entry of this bss */
	wbd_slave_add_bss_nbr(pbss);
}

/* Callback from IEEE 1905 module to deinit the BSS on interface */
static void
wbd_ieee1905_bss_deinit_cb(i5_dm_bss_type *pbss)
{
	wbd_ds_bss_deinit(pbss);

	/* Delete static neighbor list entry */
	wbd_slave_del_bss_nbr(pbss);
}

/* Callback from IEEE 1905 module to Create the BSS on interface */
static int
wbd_ieee1905_create_bss_on_ifr_cb(char *ifname,
	ieee1905_glist_t *bssinfo_list, ieee1905_policy_config *policy, unsigned char policy_type)
{
	return (wbd_slave_create_bss_on_ifr(g_wbdinfo, ifname, bssinfo_list, policy, policy_type));
}

/* Callback from IEEE 1905 module to get interface info */
static int
wbd_ieee1905_get_interface_info_cb(char *ifname, ieee1905_ifr_info *info)
{
	return (wbd_slave_get_interface_info_cb(ifname, info));
}

/* Callback from IEEE 1905 module when the agent gets backhaul STEER request */
static void
wbd_ieee1905_bh_steer_request_cb(char *ifname, ieee1905_backhaul_steer_msg *bh_steer_req)
{
	WBD_DEBUG("Received callback: Backhaul STA["MACDBG"] is moving to BSSID["MACDBG"]\n",
		MAC2STRDBG(bh_steer_req->bh_sta_mac), MAC2STRDBG(bh_steer_req->trgt_bssid));
	wbd_slave_process_bh_steer_request_cb(g_wbdinfo->hdl, bh_steer_req);
}

/* Callback from IEEE 1905 module when the agent gets beacon metrics query */
static int
wbd_ieee1905_beacon_metrics_query_cb(ieee1905_beacon_request *query)
{
	i5_dm_clients_type *i5_sta;

	WBD_DEBUG("Received callback: STA["MACDBG"] Beacon metrics query\n",
		MAC2STRDBG(query->sta_mac));

	i5_sta = wbd_ds_find_sta_in_device(i5DmGetSelfDevice(), query->sta_mac, NULL);
	if (!i5_sta) {
		WBD_WARNING("STA["MACF"] does not exist\n", ETHERP_TO_MACF(query->sta_mac));
		return -1;
	}

	if (WBD_PER_CHAN_BCN_REQ(g_wbdinfo->flags)) {
		return wbd_slave_process_per_chan_beacon_metrics_query_cb(g_wbdinfo, i5_sta, query);
	} else {
		return wbd_slave_process_beacon_metrics_query_cb(g_wbdinfo, i5_sta, query);
	}
}

/* Callback from IEEE 1905 module when the agent gets Multi-AP Policy configuration */
static void
wbd_ieee1905_policy_configuration_cb(ieee1905_policy_config *policy, unsigned short rcvd_policies,
	ieee1905_vendor_data *in_vndr_tlv)
{
	WBD_DEBUG("Received callback: Multi-AP Policy Configuration\n");
	return (wbd_slave_policy_configuration_cb(g_wbdinfo, policy, rcvd_policies, in_vndr_tlv));
}

/* Find IF Self Device is/was in PATH of STA or not, Process if Yes */
static int
wbd_slave_process_client_in_path(wbd_info_t *info, i5_dm_device_type *parent_device,
	i5_dm_clients_type *i5_assoc_sta, map_client_status_t client_status)
{
	int ret = WBDE_DS_UN_PATH, device_in_path = 0;
	char out_wds_ifname[IFNAMSIZ];
	unsigned char wds_NbIF[MAC_ADDR_LEN], new_wds_NbIF[MAC_ADDR_LEN];
	i5_dm_device_type *self_device = i5DmGetSelfDevice();
	i5_dm_clients_type *i5_new_assoc_sta;
	i5_dm_device_type *new_parent_device;

	WBD_ENTER();

	/* Validate args */
	WBD_ASSERT_ARG(info, WBDE_INV_ARG);
	WBD_ASSERT_ARG(i5_assoc_sta, WBDE_INV_ARG);
	WBD_ASSERT_NULLMAC((struct ether_addr *)i5_assoc_sta->mac, "STA In PATH item");
	WBD_ASSERT_ARG(parent_device, WBDE_INV_ARG);
	bzero(out_wds_ifname, IFNAMSIZ);
	bzero(wds_NbIF, MAC_ADDR_LEN);

	/* IF Self Device = Parent Device, STA Added/Removed to Self, Skip */
	if (self_device == parent_device) {
		WBD_INFO("STA["MACDBG"] got %s In Self_Device["MACDBG"]. "
			"Skip In PATH Processing.\n", MAC2STRDBG(i5_assoc_sta->mac),
			((client_status == MAP_CLIENT_ADDED) ? "ADDED" : "REMOVED"),
			MAC2STRDBG(self_device->DeviceId));
		goto end;
	}

	/* Find IF Self Device is/was in PATH of STA or not, If NOT Skip */
	device_in_path = i5DmFindDeviceInPath(self_device, parent_device,
		wds_NbIF, MAC_ADDR_LEN);
	WBD_DEBUG("Nearest Neighbor's BH_STA_MAC["MACDBG"]\n",
		MAC2STRDBG(wds_NbIF));
	if (!device_in_path || (eacmp(wds_NbIF, &ether_null) == 0)) {
		WBD_INFO("STA["MACDBG"] was NOT in PATH of Self_Device["MACDBG"] while %s.\n",
			MAC2STRDBG(i5_assoc_sta->mac), MAC2STRDBG(self_device->DeviceId),
			((client_status == MAP_CLIENT_ADDED) ? "ADDED" : "REMOVED"));
		goto end;
	}
	WBD_INFO("STA["MACDBG"] in PATH of wds_scb["MACDBG"] while %s.\n",
		MAC2STRDBG(i5_assoc_sta->mac), MAC2STRDBG(wds_NbIF),
		((client_status == MAP_CLIENT_ADDED) ? "ADDED" : "REMOVED"));

	if (client_status == MAP_CLIENT_REMOVED) {
		/* Check if the client is added in another device */
		i5_new_assoc_sta = i5DmFindClientNewEntryInTopology(i5_assoc_sta);

		/* If exists, check if the new device of this sta is in the path.
		 * If yes, don't generate event.
		 */
		if (i5_new_assoc_sta) {
			new_parent_device = I5_DEV_FROM_CLIENT(i5_new_assoc_sta);
			if (self_device == new_parent_device) {
				WBD_INFO("STA["MACDBG"] Associated with Self_Device["MACDBG"]\n",
					MAC2STRDBG(i5_assoc_sta->mac),
					MAC2STRDBG(self_device->DeviceId));
				ret = WBDE_OK;
				goto end;
			}
			if (i5DmFindDeviceInPath(self_device, new_parent_device, new_wds_NbIF,
				MAC_ADDR_LEN) == 1) {
				WBD_INFO("STA["MACDBG"] still in PATH of wds_scb["MACDBG"]\n",
					MAC2STRDBG(i5_assoc_sta->mac), MAC2STRDBG(wds_NbIF));
				ret = WBDE_OK;
				goto end;
			} else {
				WBD_INFO("STA["MACDBG"] in mesh, not in PATH wds_scb["MACDBG"]\n",
					MAC2STRDBG(i5_assoc_sta->mac), MAC2STRDBG(wds_NbIF));
			}
		} else {
			WBD_INFO("STA["MACDBG"] Disassociated\n", MAC2STRDBG(i5_assoc_sta->mac));
		}
	}

	/* Send AppEvent with appropriate status = ADDED / REMOVED */
	wbd_appeventd_client_path_changed(APP_E_WBD_SLAVE_CLIENT_PATH_CHANGED,
		(struct ether_addr *)i5_assoc_sta->mac, (struct ether_addr *)wds_NbIF,
		client_status);

	ret = WBDE_OK;
end:
	WBD_EXIT();
	return ret;
}

/* Callback from IEEE 1905 module when the STA got added in the data model */
static void
wbd_ieee1905_sta_added_cb(i5_dm_clients_type *i5_assoc_sta)
{
	i5_dm_bss_type *i5_bss;
	i5_dm_interface_type *i5_ifr;
	i5_dm_device_type *i5_device;

	i5_bss = (i5_dm_bss_type*)WBD_I5LL_PARENT(i5_assoc_sta);
	i5_ifr = (i5_dm_interface_type*)WBD_I5LL_PARENT(i5_bss);
	i5_device = (i5_dm_device_type*)WBD_I5LL_PARENT(i5_ifr);
	WBD_INFO("Received callback: %sSTA "MACDBG" got Associated on BSS "MACDBG"\n",
		I5_CLIENT_IS_BSTA(i5_assoc_sta)? "Backhaul ": "", MAC2STRDBG(i5_assoc_sta->mac),
		MAC2STRDBG(i5_bss->BSSID));

	wbd_ds_sta_init(g_wbdinfo, i5_assoc_sta);

	/* If the BSS is backhaul BSS, then its a backhaul STA. Create the bakchual STA weak
	 * client watch dog timer if not exists
	 */
	if (I5_CLIENT_IS_BSTA(i5_assoc_sta)) {
		if (i5_device == i5DmGetSelfDevice()) {
			wbd_slave_create_backhaul_sta_weak_client_watchdog_timer(g_wbdinfo);
		}
	}

	if (I5_CLIENT_IS_MLO(i5_assoc_sta) && (i5_device == i5DmGetSelfDevice())) {
		wbd_slave_update_sta_mld_config(i5_bss, i5_assoc_sta);
	}

#ifdef BCM_APPEVENTD
	/* Is Self Device in PATH of STA, Process if Yes */
	if (!I5_CLIENT_IS_BSTA(i5_assoc_sta)) {
		wbd_slave_process_client_in_path(g_wbdinfo,
			i5_device, i5_assoc_sta, MAP_CLIENT_ADDED);
	}
#endif	/* BCM_APPEVENTD */
}

/* Callback from IEEE 1905 module when the STA got removed from the data model */
static void
wbd_ieee1905_sta_removed_cb(i5_dm_clients_type *i5_assoc_sta)
{
	int ret = WBDE_OK;
	i5_dm_bss_type *i5_bss;
	i5_dm_interface_type *i5_ifr;
	i5_dm_device_type *i5_device;

	i5_bss = (i5_dm_bss_type*)WBD_I5LL_PARENT(i5_assoc_sta);
	i5_ifr = (i5_dm_interface_type*)WBD_I5LL_PARENT(i5_bss);
	i5_device = (i5_dm_device_type*)WBD_I5LL_PARENT(i5_ifr);
	WBD_INFO("Received callback: %sSTA "MACDBG" got Removed from BSS "MACDBG"\n",
		I5_CLIENT_IS_BSTA(i5_assoc_sta)? "Backhaul ": "", MAC2STRDBG(i5_assoc_sta->mac),
		MAC2STRDBG(i5_bss->BSSID));

#ifdef BCM_APPEVENTD
	/* Is Self Device in PATH of STA, Process if Yes */
	if (!I5_CLIENT_IS_BSTA(i5_assoc_sta)) {
		wbd_slave_process_client_in_path(g_wbdinfo,
			i5_device, i5_assoc_sta, MAP_CLIENT_REMOVED);
	}
#endif	/* BCM_APPEVENTD */

	/* Slave Create Quit STA Timer for this STA */
	wbd_create_quit_sta_timer(g_wbdinfo, (struct ether_addr*)i5_assoc_sta->mac,
		APP_E_WBD_SLAVE_CLIENT_STATUS_CHANGED, &ret);

	wbd_ds_remove_beacon_report(g_wbdinfo, (struct ether_addr*)&(i5_assoc_sta->mac));

	return (wbd_ds_sta_deinit(i5_assoc_sta));
}

/* Callback from IEEE 1905 module to inform AP auto configuration */
static void
wbd_ieee1905_ap_configured_cb(i5_dm_device_type *i5_device, i5_dm_interface_type *i5_ifr,
	int if_band)
{
	i5_dm_device_type *self_device = i5DmGetSelfDevice();

	if (!i5_device || !i5_ifr) {
		return;
	}

	WBD_DEBUG("Received callback: AP autoconfigured on Device ["MACDBG"] Radio["MACDBG"]"
		"in band [%d]\n", MAC2STRDBG(i5_device->DeviceId), MAC2STRDBG(i5_ifr->InterfaceId),
		if_band);
	/* Check if M2 is received for all Wireless Interfaces */
	if (i5DmIsAllInterfacesConfigured()) {

		if ((wbd_ds_is_fbt_possible_on_agent() == WBDE_DS_FBT_NT_POS) &&
			!WBD_IS_RC_RESTART_REQUIRED(g_wbdinfo->flags)) {
#ifdef BCM_APPEVENTD
			/* Raise and send MAP init end event to appeventd. */
			wbd_appeventd_map_init(APP_E_WBD_SLAVE_MAP_INIT_END,
				(struct ether_addr*)ieee1905_get_al_mac(), MAP_INIT_END,
				MAP_APPTYPE_SLAVE);
#endif /* BCM_APPEVENTD */
			blanket_nvram_prefix_set(NULL, NVRAM_MAP_AGENT_CONFIGURED, "1");
		}
#ifdef BCM_APPEVENTD
		if (!I5_DEV_IS_CTRL_FOUND_EVENT_RAISED(self_device)) {
			/* MAP Agent Added into mesh network and sent to appeventd */
			wbd_appevetd_controller_status_changed(
				APP_E_WBD_SLAVE_CONTROLLER_STATUS_CHANGED,
				(struct ether_addr*)i5_device->DeviceId, MAP_CONTROLLER_ADDED);
			self_device->dev_flags |= I5_DEV_FLAG_CTRL_FOUND_EVENT_RAISED;
		 }
#endif	/* BCM_APPEVENTD */
#ifdef WLHOSTFBT

		if (!(g_wbdinfo->wbd_slave->flags & WBD_BKT_SLV_FLAGS_SEND_FBT_REQ)) {
			int is_updated = FALSE;

			/* If FBT generate local is set on all interfaces and
			 * Controller is sending FBT configurations in M2,
			 * and Security is not WPA3, then
			 * Agent can skip sending FBT Request, and set
			 * FBT based on FBT configurations sent in M2.
			 * If Controller want to Disable FBT on Agents, it will send MDID = 0.
			*/
			WBD_INFO("MDID in M2 is received for all the interfaces. "
				"now enable FBT on the device from M2 FBT data\n");
			wbd_slave_set_fbt_on_agent_using_m2(g_wbdinfo, &is_updated);
			if (is_updated) {
				WBD_INFO("Need to update the FBT AKMs and IOVARs\n");
				wbd_slave_update_akm_with_fbt();
				wbd_slave_apply_fbt_iovars();
			}
		}
#endif /* WLHOSTFBT */

		/* Create timer to Process M2 is received for all Wireless Interfaces */
		wbd_slave_create_all_m2_received_timer(0);

		/* Create timer to Process M2 is received and
		 * Channel Selection is finished for all Wireless Interfaces
		 */
		wbd_slave_create_all_ap_configured_timer();

	}
}

/* Callback from IEEE 1905 module to indicate channel change of interface on device */
static void
wbd_ieee1905_interface_chan_change_cb(i5_dm_interface_type *i5_ifr)
{
	return wbd_slave_process_nbr_chanspec_change(i5_ifr);
}

/*       If it returns : 0 : Start WSC M1 immediately
 * else if it returns : 1 : Start NIP immediately
 * else if it returns : 2 : Caller API : Timer or hsreload to take appropriate action
 */
static int
wbd_is_start_with_nip(wbd_info_t *info, i5_dm_device_type *ctrl_device,
	i5_dm_device_type *self_device)
{
	int is_start_nip = 0;
	WBD_ENTER();

	/* If Agent or Controller do NOT support DPP Onboarding, Start WSC M1 immediately */
	if (!wbd_slave_is_dpp_onboarding_possible(ctrl_device, self_device)) {
		WBD_INFO("Either Agent or Controller NOT supporting DPP Onboarding. Start WSC "
			"M1 immediately\n");
		goto end;
	}

	/* If Agent & Controller support DPP Onboarding & Connector is not set
	 * Start NIP immediately
	 */
	if (WBD_IS_NVRAM_SET(blanket_nvram_prefix_safe_get(WBD_HS_MAP_AGENT_PREFIX,
		NVRAM_DPP_CONNECTOR))) {
		WBD_INFO("Connector is set. Start NIP immediately\n");
		is_start_nip = 1;
		goto end;
	}

	/* If It is Repeater's Agent,
	 * Agent & Controller support DPP Onboarding & Connector is not set.
	 * So Agent has not done DPP Onboarding. Start WSC M1 immediately
	 */
	if (!MAP_IS_CONTROLLER(info->map_mode)) {
		WBD_INFO("This device is not RootAP[0x%x] and Connector is not set. Start WSC "
			"M1 immediately\n", info->map_mode);
		goto end;
	}

	is_start_nip = 2;

end:
	WBD_EXIT();
	return is_start_nip;
}

/* Timer Callback to Start M1 or NIP(DPP)
 * if all the BSS are up, start M1/NIP. Otherwise restart the timer again
 */
void
wbd_slave_start_m1_or_nip_timer_cb(bcm_usched_handle *hdl, void *arg)
{
	int ret = WBDE_OK, send_m1_or_nip = 1;
	wbd_info_t *info = (wbd_info_t *)arg;
	wbd_slave_item_t *slave = NULL;
	dll_t *slave_item_p;
	i5_dm_device_type *self_device = NULL;
	i5_dm_device_type *ctrl_device = NULL;
	char slave_prim_ifname[IFNAMSIZ];
	uint8 idx = 0xFFu;
	uint8 sub_idx =	0xFFu;
	i5_dm_interface_type *i5_ifr;
	WBD_ENTER();

	if (!info) {
		WBD_WARNING("Invalid slave\n");
		goto end;
	}

	self_device = i5DmGetSelfDevice();

	i5_ifr = i5DmFindPoweredDownIfrInSelfDev(NULL);
	if (i5_ifr) {
		WBD_WARNING("Interface %s is powered down. Skip configuration\n", i5_ifr->ifname);
		wbd_blanket_util_vap_up_on_disconnected_bstas(self_device);
		goto end;
	}

	BCM_REFERENCE(sub_idx);

	/* Traverse br0 Slave Item List for this Blanket Slave for each band */
	foreach_glist_item(slave_item_p, info->wbd_slave->br0_slave_list) {
		/* Choose Slave Info based on band */
		slave = (wbd_slave_item_t*)slave_item_p;
		if (slave->wbd_ifr.enabled) {
			continue;
		}

		sscanf(slave->wbd_ifr.ifr.ifr_name, "wl%hhd.%hhd", &idx, &sub_idx);
		snprintf(slave_prim_ifname, sizeof(slave_prim_ifname), "wl%hhd", idx);
		/* Do not fill interface information for powered-down radio. Additionally,
		 * avoid initiating autoconfiguration when an interface is being powered up but
		 * has not yet been added to the datamodel.
		 */
		if (self_device->power_down_radio_bitmap) {
			if ((idx >= 0) && (idx < NBITS(self_device->power_down_radio_bitmap))) {
				if (isbitset(self_device->power_down_radio_bitmap, idx)) {
					if (wbd_slave_validate_dsps_powerdown(slave_prim_ifname,
						FALSE) != WBDE_OK) {
						goto create_timer;
					}
					continue;
				}
			}
		}

		wbd_slave_linkup_fill_interface_info(slave, TRUE);
		if (!slave->wbd_ifr.enabled) {
			send_m1_or_nip = 0;
			break;
		}
	}

	ctrl_device = i5DmFindController();

	if (!(send_m1_or_nip && self_device && ctrl_device)) {
		goto create_timer;
	}

	/* If Enrollee Agent & Controller both support DPP Onboarding : Start DPP NIP */
	if ((ret = wbd_is_start_with_nip(info, ctrl_device, self_device))) {

		/* If DPP Connector Available : Start DPP NIP */
		if (ret == 1) {
			WBD_INFO("All Slaves are enabled : Start DPP Network Introduction "
				"Protocol immediatedly with Controller["MACF"]\n",
				ETHERP_TO_MACF(ctrl_device->DeviceId));

			ret = wbd_slave_start_nip(ctrl_device);
			if (ret != WBDE_OK) {
				goto create_timer;
			}

		/* Else : Wait for Agent to Perform HSRELOAD CLI */
		} else {
			WBD_INFO("All Slaves are enabled : Agent will Reload Standalone "
				"Hostapd/Supplicant, then Start NIP with "
				"Controller["MACF"]\n",
				ETHERP_TO_MACF(ctrl_device->DeviceId));
		}

	/* Else : Start Start WSC M1/M2 */
	} else {
		WBD_INFO("All Slave's enabled start sending M1 immediatedly \n");
		ieee1905_start_m1();
	}

	goto end;

create_timer:
	wbd_remove_timers(hdl, wbd_slave_start_m1_or_nip_timer_cb, info);

	ret = wbd_add_timers(hdl, info, WBD_MSEC_USEC(WBD_SLEEP_START_M1_OR_NIP_FAIL),
		wbd_slave_start_m1_or_nip_timer_cb, 0);
	if (ret != WBDE_OK) {
		WBD_WARNING("Interval[%d] Failed to create start M1 or NIP timer\n",
			WBD_SLEEP_START_M1_OR_NIP_FAIL);
	}

end:
	WBD_EXIT();
}

/* Agent Process Chirp Hash sent in 1905 AP-Autoconfiguration Response by Controller */
static int
wbd_slave_process_ap_auto_config_resp_chirp(i5_dpp_chirp_value_t *recv_dpp_chirp)
{
	int ret = WBDE_OK, found_own_chirp = 0, fdbits = 0;
	wbd_info_t *info = wbd_get_ginfo();
	wbd_hs_ctrl_t *supp_ctrl_hdl = &info->supp_ctrl_hdl;
	i5_dm_device_type *self_device = i5DmGetSelfDevice();
	i5_dm_network_topology_type *i5_topology = ieee1905_get_datamodel();
	wbd_dpp_chirp_item_t *dpp_chirp_item = NULL;
	WBD_ENTER();

	WBD_ASSERT_ARG(recv_dpp_chirp, WBDE_INV_ARG);
	WBD_ASSERT_ARG(recv_dpp_chirp->hash, WBDE_INV_ARG);
	WBD_ASSERT_ARG(recv_dpp_chirp->hash_len, WBDE_INV_ARG);
	WBD_ASSERT_ARG(i5_topology->own_dpp_chirp.hash_len, WBDE_INV_ARG);
	WBD_ASSERT_ARG(i5_topology->own_dpp_chirp.hash, WBDE_INV_ARG);

	if (WBD_MSGLEVL_DEBUG_ENAB) {
		prhex("Agent Received Chirp Hash in AP-Autoconfiguration Resp",
			recv_dpp_chirp->hash, recv_dpp_chirp->hash_len);
	}
	found_own_chirp = ((recv_dpp_chirp->hash_len == i5_topology->own_dpp_chirp.hash_len) &&
		(memcmp(recv_dpp_chirp->hash, i5_topology->own_dpp_chirp.hash,
		recv_dpp_chirp->hash_len) == 0));

	if (!found_own_chirp) {
		WBD_ERROR("Agent Received Chirp Hash in 1905 AP-Autoconfiguration Resp: "
			"not matching with Own Chirp Hash.\n");
		goto end;
	}

	/* Find chirp item matching Enrollee Agent AL MAC */
	dpp_chirp_item = wbd_ds_find_dpp_chirp(info, INVALID_SOCKET,
		(struct ether_addr*)self_device->DeviceId, NULL, 0);

	/* Add chirp item for the Enrollee Agent AL MAC, if it is not found in the list */
	if (!dpp_chirp_item) {

		WBD_INFO("Enrollee Agent Received Own Chirp in in AP-Autoconfiguration Resp. "
			"Enrollee Agent can now Start DPP Authentication Protocol\n");

		/* AP-Autoconfiguration Resp received from Controller with own Chirp,
		 * Enrollee Agent shall Start Standalone Supplicant's TCP Server
		 */
		wbd_hapd_supp_start_stop_controller(TRUE, supp_ctrl_hdl,
			info->supp_dpp_ctrl_tcp_port, "enrollee");

		WBD_INFO("Didn't find DPP chirp item for Enrollee Agent["MACF"] after getting "
			"Own Chirp in AP-Autoconfiguration Resp. Add it\n",
			ETHERP_TO_MACF(self_device->DeviceId));

		dpp_chirp_item = wbd_ds_dpp_chirp_item_add(info,
			NULL, recv_dpp_chirp->hash, recv_dpp_chirp->hash_len, &ret);
		WBD_ASSERT();

		eacopy(self_device->DeviceId, &dpp_chirp_item->enrollee_mac);
		dpp_chirp_item->flags |= WBD_DPP_CHIRP_FLAGS_USE_DIRECT_ENCAP;

	} else {
		WBD_INFO("Found Own DPP chirp item for Enrollee Agent["MACF"]. "
			"Skip Processing this AP-Autoconfiguration Resp Chirp.\n",
			ETHERP_TO_MACF(self_device->DeviceId));
		goto end;
	}

	/* If the socket is invalid means, Agent has not sent DPP Authentication Request message to
	 * Supplicant. So, connect to server and wait for Controller to send the message
	 */
	if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
		WBD_INFO("New DPP Ethernet Onboarding attempt. "
			"So, connect to server for sending DPP Authentication "
			"Request message to Supplicant for Enrollee Agent["MACF"]\n",
			ETHERP_TO_MACF(self_device->DeviceId));
		/* Connect to the server */
		dpp_chirp_item->sockfd = wbd_connect_to_server(WBD_LOOPBACK_IP,
			info->supp_dpp_ctrl_tcp_port);
		if (dpp_chirp_item->sockfd == INVALID_SOCKET) {
			WBD_WARNING("Failed to connect to Supplicant TCP server. "
				"ipaddr[%s] portno[%d]\n",
				WBD_LOOPBACK_IP, info->supp_dpp_ctrl_tcp_port);
			ret = WBDE_SOCK_ERROR;
			goto end;
		}

		/* Add new socket to scheduler */
		BCM_USCHED_SETFDMASK(fdbits, BCM_USCHED_MASK_READFD);
		ret = bcm_usched_add_fd_schedule(info->hdl, dpp_chirp_item->sockfd, fdbits,
			wbd_slave_process_dpp_tcp_client_rx, (void*)dpp_chirp_item);
		if (ret != BCM_USCHEDE_OK) {
			WBD_WARNING("Failed to add client socket %d to scheduler. Error : %s\n",
				dpp_chirp_item->sockfd, bcm_usched_strerror(ret));
			goto end;
		}
	} else {
		/* If the DPP Authentication Request is already sent, Do not send it again */
		WBD_INFO("Already sent DPP Authentication Request message "
			"to Supplicant for Enrollee Agent["MACF"]. Do not send it again.\n",
			ETHERP_TO_MACF(self_device->DeviceId));
		goto end;
	}

	/* Enrollee Agent shall wait for Maximum DPP_TIMER (10 sec) to receive
	 * DPP Authentication Request from Controller
	 */
	wbd_slave_create_auth_req_wait_timer(dpp_chirp_item);

end:
	/* If any error, Agent Clear DPP Onboarding State */
	if (ret != WBDE_OK) {
		wbd_ds_clear_slave_dpp_onboarding_state(dpp_chirp_item);
	}
	WBD_EXIT();
	return found_own_chirp;
}

/* Callback from IEEE 1905 module to inform 1905 AP-Autoconfiguration Response message from
 * controller and check slave enabled to start m1 for unconfigured radio
 */
static int
wbd_ieee1905_ap_auto_config_resp_cb(i5_dm_device_type *i5_device,
	i5_dpp_chirp_value_t *recv_dpp_chirp)
{
	int ret = WBDE_OK, found_own_chirp = 0, no_bh_at_bootup;
	wbd_blanket_slave_t *wbd_slave;
	i5_dm_device_type *self_device = i5DmGetSelfDevice();
	i5_dm_interface_type *i5_ifr;
	struct ether_addr bssid;
	char prefix[IFNAMSIZ];
	i5_socket_type *psock = NULL;
	WBD_ENTER();

	/* Enable all the backhaul BSS as controller is detected */
	WBD_DEBUG("Received callback: 1905 AP-Autoconfiguration Response from Device["MACDBG"]\n",
		MAC2STRDBG(i5_device->DeviceId));
	WBD_ASSERT_ARG(g_wbdinfo->wbd_slave, WBDE_INV_ARG);

	wbd_slave = (wbd_blanket_slave_t*)g_wbdinfo->wbd_slave;

	/* For Ethernet Onboarding case,
	 * if 1905 AP-Autoconfiguration Response is sent by Controller over Ethernet
	 * And Agent receives a Chirp Hash in 1905 AP-Autoconfiguration Response. Do this only
	 * if it is not onboarded yet. Because in certification we saw, Qualcomm is always sending
	 * DPP chirp TLV in response.
	 */
	if (recv_dpp_chirp && recv_dpp_chirp->hash_len && recv_dpp_chirp->hash &&
		!WBD_IS_BKT_SLV_DPP_ONBOARDED(wbd_slave->flags)) {

		/* Agent Process Chirp Hash sent in 1905 AP-Autoconfiguration Response */
		found_own_chirp = wbd_slave_process_ap_auto_config_resp_chirp(recv_dpp_chirp);

		/* if Chirp Hash received not matching with own Chirp Hash, Skip this msg */
		if (!found_own_chirp) {
			WBD_ERROR("Agent not processing this 1905 AP-Autoconfiguration Resp.\n");
			goto end;
		}
	}

	/* If the device being added is controller and the self device is not the agent
	 * running on the controller, then only enable the backhaul BSS
	 * If "map_block_bh_at_boot_up" nvram is set, the same thing will be done
	 * for the root AP also.
	 */
	no_bh_at_bootup = blanket_get_config_val_int(NULL, NVRAM_MAP_BLOCK_BH_AT_BOOT_UP,
		WBD_DEF_BLOCK_BH_AT_BOOTUP);

	if ((!I5_IS_CTRLAGENT(self_device->flags) || no_bh_at_bootup) &&
		I5_IS_MULTIAP_CONTROLLER(i5_device->flags)) {
		WBD_INFO("Controller device "MACDBG" detected. Unblocking backhaul BSS\n",
			MAC2STRDBG(i5_device->DeviceId));
			wbd_slave_block_unblock_backhaul_sta_assoc(1);
			/* Bring up all the fronthaul BSS and backhaul BSS f it is down */
			wbd_blanket_util_enable_disable_all_bss(1,
				IEEE1905_MAP_FLAG_FRONTHAUL | IEEE1905_MAP_FLAG_BACKHAUL);
			/* If the controller is back, switch WPS to FH as registrar. */
			if (atoi(blanket_nvram_safe_get(NVRAM_MAP_ONBOARDED))) {
				blanket_nvram_prefix_unset(NULL, NVRAM_WPS_ON_STA);
			}
	}
	wbd_slave->n_ap_auto_config_search = 0;

	if (i5_device->psock) {
		psock = (i5_socket_type*)i5_device->psock;
		WBD_INFO("Controller is reachable through ifname[%s] and MAC["MACF"]\n",
			psock->u.sll.ifname, ETHERP_TO_MACF(psock->u.sll.mac_address));
	}

	/* Go thorugh each interface to find a STA interface to store the BSSID */
	foreach_i5glist_item(i5_ifr, i5_dm_interface_type, self_device->interface_list) {
		if (!I5_IS_IFR_WIRELESS(i5_ifr->flags) ||
			!I5_IS_BSS_STA(i5_ifr->mapFlags)) {
			continue;
		}

		/* If controller is not reachable in this MAC, then do not store the BSSID */
		if (psock && (eacmp(psock->u.sll.mac_address, i5_ifr->InterfaceId))) {
			continue;
		}

		bzero(&bssid, sizeof(bssid));
		if (blanket_get_bssid(i5_ifr->ifname, &bssid) == WBDE_OK) {
			/* If the BSSID is not NULL store it in NVRAM */
			if (!(ETHER_ISNULLADDR(&bssid))) {
				/* Get Prefix from OS specific interface name */
				blanket_get_interface_prefix(i5_ifr->ifname, prefix,
					sizeof(prefix));
				wbd_slave_store_bssid_nvram(prefix, (unsigned char*)&bssid, 0);
				eacopy(&bssid, i5_ifr->bssid);
				break;
			}
		}
	}

	/* For Wi-Fi Onboarding case,
	 * if 1905 AP-Autoconfiguration Response is sent by Controller over Wi-Fi. Also, if it is
	 * already onboarded, start NIP
	 */
	if (!recv_dpp_chirp || WBD_IS_BKT_SLV_DPP_ONBOARDED(wbd_slave->flags)) {

		/* Start M1 or NIP, Ensuring all BSS are up, Start Timer for it otherwise */
		wbd_slave_start_m1_or_nip_timer_cb(g_wbdinfo->hdl, g_wbdinfo);
	}

end:
	WBD_EXIT();

	return WBDE_OK;
}

/* Callback from IEEE 1905 module when the agents want to process cac msg */
static void
wbd_ieee1905_process_cac_msg_cb(uint8 *al_mac, void *msg, uint32 msg_type)
{
	WBD_DEBUG("Received ieee1905 callback: Process cac message\n");
	return wbd_slave_process_cac_msg(g_wbdinfo, al_mac, msg, msg_type);
}

/* Callback from IEEE 1905 module to inform 1905 AP-Autoconfiguration search message sent */
static void
wbd_ieee1905_ap_auto_config_search_sent()
{
	int ret = WBDE_OK;
	wbd_blanket_slave_t *wbd_slave;
	i5_dm_interface_type *i5_ifr = NULL;
	i5_dm_device_type *self_device = i5DmGetSelfDevice();
	uint32 bsta_assoc_tm = 0;

	WBD_ENTER();

	/* Enable all the backhaul BSS as controller is detected */
	WBD_DEBUG("Received callback: 1905 AP-Autoconfiguration Search Sent\n");
	WBD_ASSERT_ARG(g_wbdinfo->wbd_slave, WBDE_INV_ARG);

	wbd_slave = (wbd_blanket_slave_t*)g_wbdinfo->wbd_slave;

	wbd_slave->n_ap_auto_config_search++;

	/* If the count of AP auto configuration search exceeds max limit block the backhaul BSS */
	if (!I5_IS_CTRLAGENT(self_device->flags) &&
		(wbd_slave->n_ap_auto_config_search > wbd_slave->n_ap_auto_config_search_thld)) {
		WBD_ERROR("AP-Autoconfiguration search count %d exceeds threshold of %d. Assuming "
			"controller not reachable and blocking backhaul BSS\n",
			wbd_slave->n_ap_auto_config_search,
			wbd_slave->n_ap_auto_config_search_thld);
		wbd_slave_block_unblock_backhaul_sta_assoc(0);
		/* Bring down all the fronthaul BSS if it is up */
		wbd_blanket_util_enable_disable_all_bss(0,
			IEEE1905_MAP_FLAG_FRONTHAUL);
		/* If the controller is not reachable, switch WPS to bSTA as enrollee. */
		blanket_nvram_prefix_set(NULL, NVRAM_WPS_ON_STA, "1");

		/* Disconnect backhaul link if the number of AP auto config searches exceeds
		 * threshold and controller isn't found at poll interval.
		 */
		if (wbd_slave->bsta_poll_period &&
			(wbd_slave->n_ap_auto_config_search % wbd_slave->bsta_poll_period != 0)) {
			goto end;
		}

		if ((i5_ifr = wbd_slave_is_other_bsta_associated(FALSE, TRUE, NULL)) == NULL) {
			WBD_INFO("No bakchaul STA associated yet!\n");
			goto end;
		}

		/* If the interface is an Aux link in an associated MLO bSTA, use its main */
		if (I5_IS_IFR_BSTA_MLO_ENAB(i5_ifr->flags) &&
			!ETHER_ISNULLADDR(i5_ifr->bsta_peer_mld) &&
			!I5_IFR_IS_MAIN_LINK(i5_ifr)) {
			i5_dm_interface_type *i5_ifr_main = i5DmFindMainMLOLinkInterface();

			if (I5_IS_IFR_BSTA_MLO_ENAB(i5_ifr_main->flags) &&
				!ETHER_ISNULLADDR(i5_ifr_main->bsta_peer_mld) &&
				(eacmp(i5_ifr_main->bsta_peer_mld, i5_ifr->bsta_peer_mld) == 0)) {
				i5_ifr = i5_ifr_main;
			}

		}

		bsta_assoc_tm = wbd_slave_bsta_time_since_associated(i5_ifr->ifname, NULL, NULL);
		if (bsta_assoc_tm > wbd_slave->bsta_assoc_thld) {
			WBD_ERROR("Controller is not reachable although bSTA connection exist "
				"over %s. Disconnecting\n", i5_ifr->ifname);
			blanket_disassoc_sta(i5_ifr->ifname, NULL, DOT11_RC_AP_INITIATED);
		}
	}

end:
	WBD_EXIT();
}

/* Callback from IEEE 1905 module to remove and deauth STA from assoclist */
static void
wbd_ieee1905_remove_and_deauth_sta_cb(char *ifname, unsigned char *parent_bssid,
	unsigned char *sta_mac)
{
	wbd_slave_remove_and_deauth_sta(ifname, parent_bssid, sta_mac);
}

/* Callback from IEEE 1905 module to Process Channel Scan Request by Agent */
static void
wbd_ieee1905_channel_scan_req_cb(unsigned char *src_al_mac,
	ieee1905_chscan_req_msg *chscan_req)
{
	WBD_DEBUG("Received callback: Process Channel Scan Request by Agent\n");

	return wbd_slave_process_channel_scan_req_cb(src_al_mac, chscan_req);
}

/* Callback from IEEE 1905 module to prepare cac complete payload */
static void
wbd_ieee1905_prepare_cac_complete_cb(uint8 **pbuf, uint32 *payload_len)
{
	wbd_slave_prepare_cac_complete_tlv_payload(pbuf, payload_len);
}

/* Callback from IEEE 1905 module to prepare cac complete payload */
static void
wbd_ieee1905_prepare_cac_status(uint8 **pbuf, uint16 *payload_len)
{
	wbd_slave_prepare_cac_status_payload(pbuf, payload_len);
}

/* Callback from IEEE 1905 module to prepare cac capability for cac capable radios */
static void
wbd_ieee1905_prepare_cac_capability_cb(uint8 **pbuf, uint16 *payload_len)
{
	wbd_slave_prepare_cac_capability(pbuf, payload_len);
}

/* Callback from IEEE 1905 module to get backhaul STA profile */
static unsigned char
wbd_ieee1905_get_bh_sta_profile_cb(char *ifname)
{
	WBD_INFO("Get profile for ifname %s\n", ifname);

	return wbd_blanket_get_bh_sta_profile(ifname);
}

/* Callback from IEEE 1905 module to set or unset association disallowed attribute in beacon */
static unsigned char
wbd_ieee1905_mbo_assoc_disallowed_cb(char *ifname, unsigned char reason)
{
	WBD_INFO("Set or Unset association disallowed attribute in beacon. Ifname[%s] reason[%d]\n",
		ifname, reason);

	return wbd_blanket_mbo_assoc_disallowed(ifname, reason);
}

/* Callback from IEEE 1905 module to set DFS channel clear, as indicated by the controller */
static void
wbd_ieee1905_set_dfs_chan_clear_cb(char *ifname, ieee1905_chan_pref_rc_map *chan_pref)
{
	wbd_blanket_set_dfs_chan_clear(ifname, chan_pref);
}

/* Callback from IEEE 1905 module to get the primary VLAN ID for the backhaul STA interface */
static unsigned short
wbd_ieee1905_get_primary_vlan_id(char *ifname)
{
	unsigned short vlan_id = 0;

	WBD_INFO("Get primary VLAN ID for ifname %s\n", ifname);

	blanket_get_primary_vlan_id(ifname, &vlan_id);

	return vlan_id;
}

/* Call back from IEEE1905 to Enable/Disable CCE advertisement in beacons and probe responses on
 * all the fronthaul BSS in this device
 */
static void
wbd_ieee1905_dpp_cce_indication_cb(int enable)
{
	wbd_blanket_dpp_cce_indication(enable);
}

/* Got chirp notification message. Send it to Hostapd */
static void
wbd_ieee1905_dpp_chirp_notification_cb(i5_dpp_chirp_value_t *dpp_chirp,
	unsigned char *neighbor_al_mac)
{
	wbd_slave_process_dpp_chirp_notification(dpp_chirp, neighbor_al_mac);
}

/* Got 1905 Proxied Encap message. Send it to Hostapd */
static void
wbd_ieee1905_dpp_proxied_encap_cb(i5_1905_encap_dpp_t *dpp_1905_encap,
	i5_dpp_chirp_value_t *dpp_chirp, unsigned char *neighbor_al_mac)
{
	wbd_slave_process_dpp_proxied_encap(dpp_1905_encap, dpp_chirp, neighbor_al_mac);
}

/* Got Direct Encap DPP message. Process it. */
static void
wbd_ieee1905_dpp_direct_encap_cb(i5_direct_encap_dpp_t *dpp_direct_encap,
	unsigned char *neighbor_al_mac)
{
	wbd_slave_process_dpp_direct_encap(dpp_direct_encap, neighbor_al_mac);
}

/* Got AgentList message. Process it. */
static void
wbd_ieee1905_process_agentlist_cb(ieee1905_glist_t *agent_list,
	unsigned char *neighbor_al_mac)
{
	wbd_slave_process_agentlist(agent_list, neighbor_al_mac);
}

/* Callback function to process dpp bootstrap uri */
static void
wbd_ieee1905_notify_command_cb(uint32 action_id, void *arg)
{
	wbd_info_t *info = wbd_get_ginfo();

	switch (action_id) {
		case I5_NOTIFY_CMD_START_NIP:
		{
			WBD_INFO("IEEE1905 notification to Start NIP\n");
			/* Start M1 or NIP, Ensuring all BSS are up, Start Timer for it otherwise */
			wbd_slave_start_m1_or_nip_timer_cb(info->hdl, info);
		}
		break;

		case I5_NOTIFY_CMD_AP_bSTA_MLD_CONFIG:
		{
			WBD_INFO("IEEE1905 notification to Configure AP/bSTA MLD Configuration\n");
			if (*((uint8*)arg) == I5_TLV_MLD_TYPE_AP) {
				wbd_slave_reconfigure_ap_mld();
			} else if (*((uint8*)arg) == I5_TLV_MLD_TYPE_bSTA) {
				wbd_slave_reconfigure_bsta_mld();
			} else {
				WBD_ERROR("unknown MLD Type %u\n", *((uint8*)arg));
			}
		}
		break;

		default:
			WBD_INFO("Unhandled Notificaiton(%u) from IEEE1905\n", action_id);
			break;
	}
}

/* Callback from ieee1905 to get JSON encoded dpp config request obj */
static void
wbd_ieee1905_get_dpp_config_req_obj_cb(char **obj, unsigned int *obj_len)
{
	char *config_req_obj = wbd_json_create_dpp_config_req_obj();

	if (config_req_obj) {
		*obj = config_req_obj;
		*obj_len = strlen(config_req_obj);
	} else {
		*obj = NULL;
		*obj_len = 0;
	}
}

/* Callback function to parse dpp config response data */
static void
wbd_ieee1905_parse_dpp_config_resp_obj_cb(void *data, ieee1905_client_bssinfo_type *out_bss_info)
{
	int ret = WBDE_OK;
	WBD_ENTER();

	WBD_ASSERT_ARG(data, WBDE_INV_ARG);
	WBD_ASSERT_ARG(out_bss_info, WBDE_INV_ARG);

	WBD_DEBUG("DPP config resp obj %s \n", (char*)data);

	(void)wbd_json_parse_dpp_config_resp_obj(data, out_bss_info);

	WBD_DEBUG("BSS info data: RUID["MACDBG"] ssid_len[%d] ssid[%s] auth[0x%x] "
		"encr[0x%x] pwd_len[%d] Password[%s] map_flag[0x%x] tear_down %d "
		"closed [%d] isolate[%d] flags[0x%x] disabled[%d] fbt mdid[%d] "
		"ft policy[%d] reassoc interval[%d] \nconnector[%s] \ncsign[%s]\n",
		MAC2STRDBG(&out_bss_info->RUID),
		out_bss_info->ssid.SSID_len, out_bss_info->ssid.SSID,
		out_bss_info->AuthType, out_bss_info->EncryptType,
		out_bss_info->NetworkKey.key_len, out_bss_info->NetworkKey.key,
		out_bss_info->map_flag, out_bss_info->TearDown, out_bss_info->Closed,
		out_bss_info->isolate, out_bss_info->flags, out_bss_info->disabled,
		out_bss_info->fbt_info.mdid, out_bss_info->fbt_info.ft_cap_policy,
		out_bss_info->fbt_info.tie_reassoc_interval,
		out_bss_info->dpp_connector, out_bss_info->dpp_csign);

end:
	WBD_EXIT();
}

/* Inform IEEE1905 about all the associated backhaul STAs */
static void
wbd_slave_notify_connected_bstas_to_iee1905(i5_dm_device_type *i5_self_dev)
{
	i5_dm_interface_type *i5_iter_ifr = NULL, *i5_ifr_main = NULL;
	unsigned short vlan_id = 0;
	bool use_main_ifr_vlan_id = FALSE;

	/* get VLAN ID for MAIN interface and update it for all the other interfaces and use it */
	i5_ifr_main = i5DmFindMainMLOLinkInterfaceInDevice(i5_self_dev);
	if (i5_ifr_main && I5_IS_BSS_STA(i5_ifr_main->mapFlags) &&
		!ETHER_ISNULLADDR(i5_ifr_main->bssid)) {

		/* Get VLAN ID for the IEEE1905 to create VLAN interface */
		blanket_get_primary_vlan_id(i5_ifr_main->ifname, &vlan_id);

		wbd_slave_update_primary_vlan_id_in_ifr(i5_self_dev, i5_ifr_main, vlan_id);

		use_main_ifr_vlan_id = TRUE;
	}

	/* Go through each interface */
	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {

		/* Only for STA interface */
		if (!I5_IS_BSS_STA(i5_iter_ifr->mapFlags)) {
			continue;
		}

		/* If the BSSID is NULL for a interface, then it is not connected to
		 * upstrem AP
		 */
		if (ETHER_ISNULLADDR(i5_iter_ifr->bssid)) {
			WBD_INFO("ifname[%s] backhaul STA is not associated\n",
				i5_iter_ifr->ifname);
			continue;
		}

		if (!use_main_ifr_vlan_id) {
			/* Get VLAN ID for the IEEE1905 to create VLAN interface */
			blanket_get_primary_vlan_id(i5_iter_ifr->ifname, &vlan_id);
		}

		WBD_INFO("ifname[%s] is associated and VLAN ID[%d]\n", i5_iter_ifr->ifname,
			vlan_id);
		ieee1905_bSTA_associated_to_backhaul_ap(i5_iter_ifr->InterfaceId,
			i5_iter_ifr->ifname, vlan_id, vlan_id ? 1 : 0);
	}

	return;
}

/* Handle the connected and disconnected backhaul STAs at boot up time. This is required bcoz
 * there will not be any events coming from the firmware which are already associated before WBD
 * comes up
 */
static int
wbd_slave_handle_bstas_on_boot()
{
	int ret = WBDE_OK, is_any_bsta_associated = 0;
	i5_dm_device_type *i5_self_dev = NULL;
	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_self_dev, &ret);

	/* Update the BSSID's of all the BSTAs. Required to know whether the BSTA is
	 * connected to not
	 */
	is_any_bsta_associated = wbd_blanket_util_update_bssids_of_all_bstas(i5_self_dev);

	/* Inform IEEE1905 about all the associated backhaul STAs */
	wbd_slave_notify_connected_bstas_to_iee1905(i5_self_dev);

	/* Set keep_ap_up to 0 for all the BSTA interfaces initially. Setting it to 1 happens
	 * later if needed
	 */
	wbd_blanket_util_set_bsta_keep_ap_up(i5_self_dev, 0);

	/* Bring up all the virtual interfaces of a BSTA which is not connected if any one of the
	 * BSTA is connected. This is required bcoz the WBD can read all the BSS details if it
	 * is up.
	 */
	if (is_any_bsta_associated) {
		wbd_blanket_util_vap_up_on_disconnected_bstas(i5_self_dev);
	}

end:
	WBD_EXIT();
	return is_any_bsta_associated;
}

/* DPP Chirp watch dog timer callback */
static void
wbd_slave_dpp_chirp_watchdog_timer_cb(bcm_usched_handle *hdl, void *arg)
{
	int ret = WBDE_INV_ARG;
	wbd_info_t *info = (wbd_info_t*)arg;
	bool is_dpp_started, is_map_onboarded;
	WBD_ENTER();

	is_dpp_started = blanket_get_config_val_int(NULL, NVRAM_DPP_STARTED, 0) ? TRUE : FALSE;
	is_map_onboarded = blanket_get_config_val_int(NULL, NVRAM_MAP_ONBOARDED, 0) ? TRUE : FALSE;

	WBD_DEBUG("DPP onboarding is %s MAP %s\n",
		(is_dpp_started ? "in progress" : "not in progress"),
		is_map_onboarded ? "Onboarded" : "Not Onboarded");

	if (is_map_onboarded) {
		WBD_INFO("MAP already onboarded - Stop chirpping\n");
		goto end;
	}

	if (is_dpp_started) {
		WBD_INFO("DPP Onboarding Started - Postpone chirp\n");
		ret = WBDE_OK;
		goto end;
	}

	/* Start DPP Chirping Procedure on all bSTAs on this Device */
	ret = wbd_blanket_util_dpp_start_stop_chirp_on_bstas(TRUE);
end:
	if (ret != WBDE_OK) {
		WBD_INFO("Remove DPP Chirp Timer\n");
		wbd_remove_timers(info->hdl, wbd_slave_dpp_chirp_watchdog_timer_cb, info);
		I5_TOPO_UNSET_CHIRP_STARTED(ieee1905_get_datamodel());
	}
	WBD_EXIT();
}

/* Create the DPP chirp watch dog timer */
static void
wbd_slave_create_dpp_chirp_watchdog_timer(wbd_info_t *info)
{
	int ret = WBDE_OK;
	WBD_ENTER();

	if (!WBD_IS_DPP_ENABLED(info->flags)) {
		goto end;
	}

	if (!WBD_IS_DPP_ONBOOT_START_CHIRP(info->wbd_slave->flags)) {
		WBD_INFO("Onboot Chirp is Disabled. Do not create DPP Chirp Timer\n");
		goto end;
	}

	if (I5_TOPO_IS_CHIRP_STARTED(ieee1905_get_datamodel())) {
		WBD_INFO("Chirp timer already running\n");
		goto end;
	}

	ret = wbd_add_timers(info->hdl, info, WBD_SEC_MICROSEC(info->wbd_slave->max.tm_dpp_chirp),
		wbd_slave_dpp_chirp_watchdog_timer_cb, 1);
	if (ret != WBDE_OK) {
		WBD_WARNING("Interval[%d] Failed to create DPP Chirp watchdog timer\n",
			info->wbd_slave->max.tm_dpp_chirp);
		goto end;
	}
	I5_TOPO_SET_CHIRP_STARTED(ieee1905_get_datamodel());

end:
	WBD_EXIT();
}

/* DPP Chirp watch dog timer callback */
static void
wbd_slave_dpp_reconfig_watchdog_timer_cb(bcm_usched_handle *hdl, void *arg)
{
	int ret = WBDE_INV_ARG;
	wbd_info_t *info = (wbd_info_t*)arg;
	bool is_dpp_started;
	int is_any_bsta_associated;
	WBD_ENTER();

	is_dpp_started = blanket_get_config_val_int(NULL, NVRAM_DPP_STARTED, 0) ? TRUE : FALSE;

	/* If DPP already in progress or already onbaorded, don't start the reconfig */
	if (is_dpp_started || i5DmFindController()) {
		WBD_INFO("Skipping DPP reconfig since, %s.\n",
			(is_dpp_started ? "reconfig is in progress" : "agent already onboarded"));
		goto end;
	}
	is_any_bsta_associated = wbd_blanket_util_update_bssids_of_all_bstas(i5DmGetSelfDevice());
	if (is_any_bsta_associated) {
		WBD_INFO("Skipping DPP reconfig since a bSTA is already associated\n");
		goto end;
	}

	/* Start DPP reconfiguration on all bSTAs on this Device */
	ret = wbd_blanket_util_start_dpp_reconfig_on_bstas();
end:
	if (ret != WBDE_OK) {
		WBD_INFO("Remove DPP Chirp Timer\n");
		wbd_remove_timers(info->hdl, wbd_slave_dpp_reconfig_watchdog_timer_cb, info);
		I5_TOPO_UNSET_CHIRP_STARTED(ieee1905_get_datamodel());
	}
	WBD_EXIT();
}

/* Create the DPP reconfig watch dog timer */
static void
wbd_slave_create_dpp_reconfig_watchdog_timer(wbd_info_t *info)
{
	int ret = WBDE_OK;
	WBD_ENTER();

	if (I5_TOPO_IS_CHIRP_STARTED(ieee1905_get_datamodel())) {
		WBD_INFO("Chirp timer already running\n");
		goto end;
	}

	ret = wbd_add_timers(info->hdl, info, WBD_SEC_MICROSEC(info->wbd_slave->max.tm_dpp_chirp),
		wbd_slave_dpp_reconfig_watchdog_timer_cb, 1);
	if (ret != WBDE_OK) {
		WBD_WARNING("Interval[%d] Failed to create DPP Reconfig watchdog timer\n",
			info->wbd_slave->max.tm_dpp_chirp);
		goto end;
	}
	I5_TOPO_SET_CHIRP_STARTED(ieee1905_get_datamodel());

end:
	WBD_EXIT();
}

/* Add all associated STA's timer callback */
static void
wbd_slave_add_associated_stas_timer_cb(bcm_usched_handle *hdl, void *arg)
{
	wbd_info_t *info = (wbd_info_t*)arg;
	wbd_slave_item_t *slave = NULL;
	dll_t *slave_item_p;
	char *name;
	WBD_ENTER();

	WBD_DEBUG("Timer callback for adding associated STAs\n");
	/* Traverse br0 Slave Item List for this Blanket Slave for each band */
	foreach_glist_item(slave_item_p, info->wbd_slave->br0_slave_list) {
		slave = (wbd_slave_item_t*)slave_item_p;
		if (!slave->wbd_ifr.enabled) {
			continue;
		}

		name = slave->wbd_ifr.ifr.ifr_name;
		WBD_INFO("Adding STAs for interface[%s]\n", name);
		/* Add all the associated clients. Also add affiliated STAs to list. Because from
		 * wbd_slave_linkup_fill_interface_info all the BSS's may not be there
		 */
		blanket_add_all_associated_stas(name, &slave->wbd_ifr.bssid, TRUE, NULL);
	}

	(void)blanket_add_all_associated_stas_from_forced_inactive_main();

	/* Cleanup the stored assoc frames list */
	wbd_slave_assoc_frames_cleanup(info);

	WBD_EXIT();
}

/* Create timer to add all associated STA's */
static void
wbd_slave_create_add_associated_stas_timer(wbd_info_t *info)
{
	int ret = WBDE_OK;
	WBD_ENTER();

	WBD_DEBUG("Create timer for adding associated STA's\n");
	ret = wbd_add_timers(info->hdl, info, WBD_SEC_MICROSEC(WBD_TM_ADD_ASSOCIATED_STAS),
		wbd_slave_add_associated_stas_timer_cb, 0);
	if (ret != WBDE_OK) {
		WBD_WARNING("Interval[%d] Failed to create add associated STAs timer\n",
			WBD_TM_ADD_ASSOCIATED_STAS);
		goto end;
	}

end:
	WBD_EXIT();
}

/* Got Error Response Message. Process it. */
static void
wbd_ieee1905_process_err_resp_msg_cb()
{
	ieee1905_err_code_t *err_resp = NULL;
	ieee1905_glist_t *err_code_list =
		(&((i5_config_type*)ieee1905_get_i5_config())->err_code_list);
	WBD_ENTER();

	foreach_iglist_item(err_resp, ieee1905_err_code_t, *err_code_list) {

		WBD_INFO("Agent Process Error Response Msg : ReasonCode[0x%02x] "
			"BSSID["MACDBG"] service_prio_rule_id[%d] qm_id[%d]\n",
			err_resp->err_code, MAC2STRDBG(err_resp->bssid),
			err_resp->service_prio_rule_id, err_resp->qm_id);
	}
	WBD_EXIT();
}

/* SmartMesh Agent Send IPC Command to Local QMD : WBD_TO_QMD_MSCS_SUCCESS */
static void
wbd_slave_send_qmd_ipc_mscs_success(i5_qosmgmt_desc_t *qosmgmt_desc)
{
	int ret = WBDE_OK;
	unsigned int descriptor_len = qosmgmt_desc->descriptor_len;
	wbd_qmd_ipc_cmd_hdr_t cmd_hdr;
	wbd_qmd_ipc_cmd_mscs_success_t *cmd_data = NULL;
	unsigned char *ipc_data = NULL;
	WBD_ENTER();

	/* Encode Generic IPC Command Header */
	wbd_qmd_ipc_encode_cmd_hdr(&cmd_hdr, WBD_QMD_IPC_CMD_VER,
		WBD_TO_QMD_MSCS_SUCCESS,
		(WBD_QMD_IPC_HDR_FIXED_LEN +
		WBD_QMD_IPC_MSCS_SUCCESS_FIXED_LEN + descriptor_len));

	WBD_DEBUG("descriptor_len[%u] cmd_hdr_sz[%u] cmd_data_sz[%u] STA["MACDBG"] "
		"Version[%u] cmd_id[%u] len[%u]\n",
		descriptor_len, WBD_QMD_IPC_HDR_FIXED_LEN,
		WBD_QMD_IPC_MSCS_SUCCESS_FIXED_LEN, MAC2STRDBG(qosmgmt_desc->client_mac),
		cmd_hdr.version, cmd_hdr.cmd_id, cmd_hdr.len);

	/* Allocate IPC Buf of size "cmd_hdr.len", includes HDR + DATA + DESCRIPTOR */
	ipc_data = (unsigned char*)wbd_malloc(cmd_hdr.len, &ret);
	if (ipc_data == NULL) {
		WBD_ERROR("Failed to allocate memory of %u bytes for IPC Command Data\n",
			cmd_hdr.len);
		goto end;
	}
	WBD_DEBUG("Successfully allocated memory of %u bytes for IPC Command Data\n",
		cmd_hdr.len);

	/* Copy Header bytes to IPC Buffer */
	memcpy(ipc_data, (unsigned char*)&cmd_hdr, WBD_QMD_IPC_HDR_FIXED_LEN);

	/* Copy Command Specific Data bytes to IPC Buffer */
	cmd_data = (wbd_qmd_ipc_cmd_mscs_success_t *)
		(&ipc_data[WBD_QMD_IPC_HDR_FIXED_LEN]);
	eacopy(qosmgmt_desc->client_mac, cmd_data->sta_mac);
	cmd_data->descriptor_len = descriptor_len;
	memcpy(cmd_data->descriptor, qosmgmt_desc->descriptor, descriptor_len);
	if (WBD_MSGLEVL_DEBUG_ENAB) {
		prhex("IPC : WBD_TO_QMD_MSCS_SUCCESS : Command Data",
			ipc_data, cmd_hdr.len);
	}

	/* WBD Agent Send IPC Command To QMD */
	WBD_DEBUG("Receiver's Agent Sending WBD_TO_QMD_MSCS_SUCCESS to Receiver's QMD\n");
	wbd_qmd_ipc_send_data(EAPD_WKSP_QMD_IPC_FM_WBD_PORT, ipc_data, cmd_hdr.len);

	if (ipc_data) {
		free(ipc_data);
	}
end:
	WBD_EXIT();
}

/* SmartMesh Agent Send IPC Command to Local QMD : WBD_TO_QMD_SCS_SUCCESS */
static void
wbd_slave_send_qmd_ipc_scs_success(ieee1905_glist_t *qosmgmt_desc_list)
{
	int ret = WBDE_OK;
	unsigned int descriptor_len = 0, next_descriptor_pos = 0;
	wbd_qmd_ipc_cmd_hdr_t cmd_hdr;
	wbd_qmd_ipc_cmd_scs_success_t *cmd_data = NULL;
	unsigned char *ipc_data = NULL;
	i5_qosmgmt_desc_t *qosmgmt_desc;
	unsigned char qosmgmt_desc_client_mac[IEEE1905_MAC_ADDR_LEN];
	WBD_ENTER();

	/* From Each QoS Management Descriptor Item, Find Total Descriptor Len */
	foreach_iglist_item(qosmgmt_desc, i5_qosmgmt_desc_t, *qosmgmt_desc_list) {
		descriptor_len += qosmgmt_desc->descriptor_len;
		eacopy(qosmgmt_desc->client_mac, qosmgmt_desc_client_mac);
	}

	/* Encode Generic IPC Command Header */
	wbd_qmd_ipc_encode_cmd_hdr(&cmd_hdr, WBD_QMD_IPC_CMD_VER,
		WBD_TO_QMD_SCS_SUCCESS,
		(WBD_QMD_IPC_HDR_FIXED_LEN +
		WBD_QMD_IPC_SCS_SUCCESS_FIXED_LEN + descriptor_len));

	WBD_DEBUG("descriptor_len[%u] cmd_hdr_sz[%u] cmd_data_sz[%u] STA["MACDBG"] "
		"Version[%u] cmd_id[%u] len[%u]\n",
		descriptor_len, WBD_QMD_IPC_HDR_FIXED_LEN,
		WBD_QMD_IPC_SCS_SUCCESS_FIXED_LEN, MAC2STRDBG(qosmgmt_desc_client_mac),
		cmd_hdr.version, cmd_hdr.cmd_id, cmd_hdr.len);

	/* Allocate IPC Buf of size "cmd_hdr.len", includes HDR + DATA + DESCRIPTOR */
	ipc_data = (unsigned char*)wbd_malloc(cmd_hdr.len, &ret);
	if (ipc_data == NULL) {
		WBD_ERROR("Failed to allocate memory of %u bytes for IPC Command Data\n",
			cmd_hdr.len);
		goto end;
	}
	WBD_DEBUG("Successfully allocated memory of %u bytes for IPC Command Data\n",
		cmd_hdr.len);

	/* Copy Header bytes to IPC Buffer */
	memcpy(ipc_data, (unsigned char*)&cmd_hdr, WBD_QMD_IPC_HDR_FIXED_LEN);

	/* Copy Command Specific Data bytes to IPC Buffer */
	cmd_data = (wbd_qmd_ipc_cmd_scs_success_t *)
		(&ipc_data[WBD_QMD_IPC_HDR_FIXED_LEN]);
	eacopy(qosmgmt_desc_client_mac, cmd_data->sta_mac);
	cmd_data->descriptor_len = descriptor_len;

	/* Append Each QoS Management Descriptor Item */
	next_descriptor_pos = 0;
	foreach_iglist_item(qosmgmt_desc, i5_qosmgmt_desc_t, *qosmgmt_desc_list) {
		memcpy(&cmd_data->descriptor[next_descriptor_pos],
			qosmgmt_desc->descriptor, qosmgmt_desc->descriptor_len);
		next_descriptor_pos += qosmgmt_desc->descriptor_len;
	}
	if (WBD_MSGLEVL_DEBUG_ENAB) {
		prhex("IPC : WBD_TO_QMD_SCS_SUCCESS : Command Data",
			ipc_data, cmd_hdr.len);
	}

	/* WBD Agent Send IPC Command To QMD */
	WBD_DEBUG("Receiver's Agent Sending WBD_TO_QMD_SCS_SUCCESS to Receiver's QMD\n");
	wbd_qmd_ipc_send_data(EAPD_WKSP_QMD_IPC_FM_WBD_PORT, ipc_data, cmd_hdr.len);

	if (ipc_data) {
		free(ipc_data);
	}
end:
	WBD_EXIT();
}

/* SmartMesh Agent Send IPC Command to Local QMD : WBD_TO_QMD_DSCP_POLICY_UPDATE */
static void
wbd_slave_send_qmd_ipc_dscp_policy_update(ieee1905_glist_t *qosmgmt_desc_list)
{
	int ret = WBDE_OK;
	unsigned int descriptor_len = 0, next_descriptor_pos = 0;
	wbd_qmd_ipc_cmd_hdr_t cmd_hdr;
	wbd_qmd_ipc_cmd_dscp_policy_update_t *cmd_data = NULL;
	unsigned char *ipc_data = NULL;
	i5_qosmgmt_desc_t *qosmgmt_desc;
	unsigned char qosmgmt_desc_client_mac[IEEE1905_MAC_ADDR_LEN];
	WBD_ENTER();

	/* From Each QoS Management Descriptor Item, Find Total Descriptor Len */
	foreach_iglist_item(qosmgmt_desc, i5_qosmgmt_desc_t, *qosmgmt_desc_list) {
		descriptor_len += qosmgmt_desc->descriptor_len;
		eacopy(qosmgmt_desc->client_mac, qosmgmt_desc_client_mac);
	}

	/* Encode Generic IPC Command Header */
	wbd_qmd_ipc_encode_cmd_hdr(&cmd_hdr, WBD_QMD_IPC_CMD_VER,
		WBD_TO_QMD_DSCP_POLICY_UPDATE,
		(WBD_QMD_IPC_HDR_FIXED_LEN +
		WBD_QMD_IPC_DSCP_POLICY_UPDATE_FIXED_LEN + descriptor_len));

	WBD_DEBUG("descriptor_len[%u] cmd_hdr_sz[%u] cmd_data_sz[%u] STA["MACDBG"] "
		"Version[%u] cmd_id[%u] len[%u]\n",
		descriptor_len, WBD_QMD_IPC_HDR_FIXED_LEN,
		WBD_QMD_IPC_DSCP_POLICY_UPDATE_FIXED_LEN,
		MAC2STRDBG(qosmgmt_desc_client_mac),
		cmd_hdr.version, cmd_hdr.cmd_id, cmd_hdr.len);

	/* Allocate IPC Buf of size "cmd_hdr.len", includes HDR + DATA + DESCRIPTOR */
	ipc_data = (unsigned char*)wbd_malloc(cmd_hdr.len, &ret);
	if (ipc_data == NULL) {
		WBD_ERROR("Failed to allocate memory of %u bytes for IPC Command Data\n",
			cmd_hdr.len);
		goto end;
	}
	WBD_DEBUG("Successfully allocated memory of %u bytes for IPC Command Data\n",
		cmd_hdr.len);

	/* Copy Header bytes to IPC Buffer */
	memcpy(ipc_data, (unsigned char*)&cmd_hdr, WBD_QMD_IPC_HDR_FIXED_LEN);

	/* Copy Command Specific Data bytes to IPC Buffer */
	cmd_data = (wbd_qmd_ipc_cmd_dscp_policy_update_t *)
		(&ipc_data[WBD_QMD_IPC_HDR_FIXED_LEN]);
	eacopy(qosmgmt_desc_client_mac, cmd_data->sta_mac);
	cmd_data->descriptor_len = descriptor_len;

	/* Append Each QoS Management Descriptor Item */
	next_descriptor_pos = 0;
	foreach_iglist_item(qosmgmt_desc, i5_qosmgmt_desc_t, *qosmgmt_desc_list) {
		memcpy(&cmd_data->descriptor[next_descriptor_pos],
			qosmgmt_desc->descriptor, qosmgmt_desc->descriptor_len);
		next_descriptor_pos += qosmgmt_desc->descriptor_len;
	}
	if (WBD_MSGLEVL_DEBUG_ENAB) {
		prhex("IPC : WBD_TO_QMD_DSCP_POLICY_UPDATE : Command Data",
			ipc_data, cmd_hdr.len);
	}

	/* WBD Agent Send IPC Command To QMD */
	WBD_DEBUG("Receiver's Agent Sending WBD_TO_QMD_DSCP_POLICY_UPDATE to Receiver's QMD\n");
	wbd_qmd_ipc_send_data(EAPD_WKSP_QMD_IPC_FM_WBD_PORT, ipc_data, cmd_hdr.len);

	free(ipc_data);

end:
	WBD_EXIT();
}

/* Set qosmapie NVRAM String from DSCP Mapping Table */
static int
wbd_slave_process_dscp_mapping_table(unsigned char *up_table)
{
	int ret = WBDE_OK;
	char nvram_val[NVRAM_MAX_VALUE_LEN] = "", prefix[NVRAM_MAX_PARAM_LEN + 2] = {0};
	i5_dm_device_type *self_device = NULL;
	i5_dm_interface_type *i5_ifr = NULL;
	i5_dm_bss_type *i5_bss = NULL;
	uint32 rc_flags = 0, iter_rc_flags = 0;
	uint8 iov_buf[WBD_MAX_BUF_256];
	uint16 iov_buf_size = 0;
	WBD_ENTER();

	/* Create qosmapie NVRAM String Value from User Priority Table */
	qosmapie_create_nvram_from_up_table(up_table, nvram_val, sizeof(nvram_val));
	WBD_DEBUG("qosmapie NVRAM String Created from User Priority Table=%s\n", nvram_val);

	/* Create qosmapie IOVAR Buffer from qosmapie NVRAM String Value */
	bzero(iov_buf, sizeof(iov_buf));
	qosmapie_create_iovbuf_from_nvram(nvram_val, iov_buf, &iov_buf_size);

	WBD_SAFE_GET_I5_SELF_DEVICE(self_device, &ret);

	/* Find interface with QosMap Enabled, Set qosmapie NVRAM & IOVAR */
	foreach_i5glist_item(i5_ifr, i5_dm_interface_type, self_device->interface_list) {

		if (!I5_IS_IFR_WIRELESS(i5_ifr->flags)) {
			continue;
		}
		if (!I5_IS_IFR_SP_QOS_MAP_SUPPORTED(i5_ifr->flags)) {
			WBD_INFO("Interface["MACDBG"] [%s] QoSMap DSCP Mapping is not supported. "
				"Do not process.\n",
				MAC2STRDBG(i5_ifr->InterfaceId), i5_ifr->wlParentName);
			continue;
		}

		foreach_i5glist_item(i5_bss, i5_dm_bss_type, i5_ifr->bss_list) {

			iter_rc_flags = 0;

			if (!I5_IS_BSS_FRONTHAUL(i5_bss->mapFlags)) {
				continue;
			}

			/* Get Prefix for this BSS */
			blanket_get_interface_prefix(i5_bss->ifname, prefix, sizeof(prefix));

			/* If value changed, Set qosmapie NVRAM */
			iter_rc_flags |= blanket_nvram_prefix_match_set(prefix,
				NVRAM_QOSMAPIE, nvram_val, FALSE);
			WBD_DEBUG("Interface["MACDBG"] NVRAM[%s%s=%s] iter_rc_flags=%d\n",
				MAC2STRDBG(i5_ifr->InterfaceId), prefix,
				NVRAM_QOSMAPIE, nvram_val, iter_rc_flags);

			/* If value changed, Set qosmapie IOVAR */
			if (iter_rc_flags) {
				wl_iovar_xtlv_set(i5_bss->ifname, "qosmgmt",
					iov_buf, iov_buf_size,
					WL_QOSMGMT_IOV_VERSION,	WL_QOSMGMT_CMD_QOSMAP_IE,
					WL_QOSMGMT_XTLV_QOSMAP_IE, BCM_XTLV_OPTION_ALIGN32);
			}
			rc_flags |= iter_rc_flags;
		}
	}
	WBD_INFO("DSCP Mapping Table NVRAM %s Changed.\n", rc_flags ? "" : "NOT");

	/* If any value is changed, Execute nvram commit */
	if (rc_flags) {
		WBD_INFO("NVRAMs Modified. nvram_commit()\n");
		nvram_commit();
	}
end:
	WBD_EXIT();
	return ret;
}

/* SmartMesh Agent Applies TID-To-Link Mapping(TTLM) Policy from PolicyConfig */
static int
wbd_slave_apply_ttlm_policy()
{
	int ret = WBDE_OK;
	i5_dm_device_type *self_device = NULL;
	i5_ttlm_policy_t *ttlm_policy = NULL;
	ieee1905_policy_config *policy =
		&((i5_config_type*)ieee1905_get_i5_config())->policyConfig;
	unsigned char max_ap_links, max_bsta_links;
	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_DEVICE(self_device, &ret);

	max_ap_links =
		((self_device->WiFi7AgentCaps.MaxLinks & IEEE1905_WiFi7_AP_MAX_LINKS_MASK)
		 >>  IEEE1905_WiFi7_AP_MAX_LINKS_SHIFT) + 1;
	max_bsta_links =
		(self_device->WiFi7AgentCaps.MaxLinks & IEEE1905_WiFi7_BSTA_MAX_LINKS_MASK) + 1;
	/* Traverse each TID-To-Link Mapping(TTLM) Policy Item in PolicyConfig */
	foreach_iglist_item(ttlm_policy, i5_ttlm_policy_t, policy->ttlm_policy_list) {

		unsigned char is_bsta_config = 0;
		i5_dm_bss_type *pdmbss = NULL;
		i5_ttlm_t *ttlm = NULL;

		WBD_INFO("Agent Apply TID-To-Link Mapping Policy for MLD["MACDBG"]\n",
			MAC2STRDBG(ttlm_policy->mld_mac_addr));

		/* TID-To Link Mapping : 1: Enable, 0: Disable */
		self_device->WiFi7AgentCaps.Caps |=
			I5_IS_SERV_PRIO_TTLM_POLF2_NEGOTIATE(ttlm_policy->policy_flag2) ?
			IEEE1905_WiFi7_TIDMAP_TIDTOANYLINK : IEEE1905_WiFi7_TIDMAP_NOTSUPP;

		/* 1: bSTA MLD, 0: AP MLD */
		is_bsta_config =
			I5_IS_SERV_PRIO_TTLM_POLF1_STA_MLD(ttlm_policy->policy_flag);

		/* Process TTLM Policy for bSTA MLD */
		if (is_bsta_config) {
			i5_dm_interface_type *self_ifr = NULL;

			/* Get Main bSTA Link Interface of bSTA MLD */
			self_ifr = i5DmFindMainMLOLinkInterfaceInDevice(self_device);

			/* Traverse each TID-To-Link Mapping (TTLM) Item in PolicyConfig */
			foreach_iglist_item(ttlm, i5_ttlm_t, ttlm_policy->ttlm_list) {
				WBD_INFO("Agent Calling MLO TTLM IOVAR for bSTA MLD["MACDBG"]\n",
					MAC2STRDBG(ttlm_policy->mld_mac_addr));

				/* Call IOVAR for bSTA MLD */
				blanket_set_mlo_tidmap(self_ifr->ifname, ttlm,
					MAP_TTLM_MODE_NS, 1, 0, max_bsta_links);
			}
			continue;
		}

		/* Process TTLM Policy for AP MLD */
		/* Find AP MLD in Self Device on Main AP Link = 0 */
		pdmbss = i5DmFindAPMLDFromDevice(self_device, ttlm_policy->mld_mac_addr, 0);
		if (!pdmbss) {
			WBD_ERROR("AP MLD["MACDBG"] Not Found on Main AP Link[0]\n",
				MAC2STRDBG(ttlm_policy->mld_mac_addr));
			continue;
		}

		/* Traverse each TID-To-Link Mapping (TTLM) Item in PolicyConfig */
		foreach_iglist_item(ttlm, i5_ttlm_t, ttlm_policy->ttlm_list) {
			WBD_INFO("Agent Calling MLO TTLM IOVAR for AP MLD["MACDBG"]\n",
				MAC2STRDBG(ttlm_policy->mld_mac_addr));

			/* Call IOVAR for AP MLD */
			blanket_set_mlo_tidmap(pdmbss->ifname, ttlm,
				MAP_TTLM_MODE_ADV, 1, 0, max_ap_links);
		}
	}

end:
	WBD_EXIT();
	return ret;
}

/* SmartMesh Agent Store TID-To-Link Mapping(TTLM) Policy in PolicyConfig */
static int
wbd_slave_store_ttlm_policy(ieee1905_glist_t *ttlm_policy_list)
{
	int ret = WBDE_OK;
	i5_dm_device_type *self_device = NULL;
	i5_ttlm_policy_t *ttlm_policy = NULL, *next_p = NULL;
	ieee1905_policy_config *policy =
		&((i5_config_type*)ieee1905_get_i5_config())->policyConfig;
	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_DEVICE(self_device, &ret);

	/* STEP 1 : Add / Remove Policy Items & TTLM Items in PolicyCofig */
	/* Traverse each TID-To-Link Mapping(TTLM) Policy Item send by Controller */
	foreach_iglist_item(ttlm_policy, i5_ttlm_policy_t, *ttlm_policy_list) {

		unsigned char is_bsta_config = 0;
		i5_dm_bss_type *pdmbss = NULL;
		i5_ttlm_policy_t *ttlm_policy_found = NULL;
		i5_ttlm_t *ttlm = NULL;

		WBD_INFO("Agent Process TID-To-Link Mapping Policy for MLD["MACDBG"]\n",
			MAC2STRDBG(ttlm_policy->mld_mac_addr));

		/* 1: bSTA MLD, 0: AP MLD */
		is_bsta_config =
			I5_IS_SERV_PRIO_TTLM_POLF1_STA_MLD(ttlm_policy->policy_flag);

		/* Find MLD MAC in TID-To-Link Mapping(TTLM) Policy in PolicyCofig */
		ttlm_policy_found = i5DmTTLMPolicyFindMLDMAC(&policy->ttlm_policy_list,
			ttlm_policy->mld_mac_addr);

		/* Store TTLM Policy for bSTA MLD */
		if (is_bsta_config) {
			i5_dm_interface_type *self_ifr = NULL;

			/* Get Main bSTA Link Interface of bSTA MLD */
			self_ifr = i5DmFindMainMLOLinkInterfaceInDevice(self_device);

			/* Check bSTA MLD in Self Device is Valid */
			if (eacmp(self_ifr->self_mld_addr,
				ttlm_policy->mld_mac_addr) != 0) {
				WBD_ERROR("TTLM Policy Item : bSTA MLD["MACDBG"] Not Found\n",
					MAC2STRDBG(ttlm_policy->mld_mac_addr));
				continue;
			}

			/* If NOT Found */
			if (!ttlm_policy_found) {
				/* Add TID-To-Link Mapping Policy Item to PolicyCofig */
				ieee1905_add_ttlm_policy_to_list(&policy->ttlm_policy_list,
					ttlm_policy->policy_flag, ttlm_policy->policy_flag2,
					ttlm_policy->mld_mac_addr, 0);
			/* If Found */
			} else {
				WBD_INFO("TTLM Policy Item : STA MLD["MACDBG"] Already Exists\n",
					MAC2STRDBG(ttlm_policy->mld_mac_addr));
			}

			continue;
		}

		/* Store TTLM Policy for AP MLD */
		/* Find AP MLD in Self Device on Main AP Link = 0 */
		pdmbss = i5DmFindAPMLDFromDevice(self_device, ttlm_policy->mld_mac_addr, 0);
		if (!pdmbss) {
			WBD_ERROR("TTLM Policy Item : AP MLD["MACDBG"] Not Found\n",
				MAC2STRDBG(ttlm_policy->mld_mac_addr));
			continue;
		}

		/* If NOT Found */
		if (!ttlm_policy_found) {
			/* Add TID-To-Link Mapping Policy Item to PolicyCofig */
			ttlm_policy_found = ieee1905_add_ttlm_policy_to_list(
				&policy->ttlm_policy_list,
				ttlm_policy->policy_flag, ttlm_policy->policy_flag2,
				ttlm_policy->mld_mac_addr, ttlm_policy->num_mapping);
		/* If Found */
		} else {
			WBD_INFO("TTLM Policy Item : AP MLD["MACDBG"] Already Exists\n",
				MAC2STRDBG(ttlm_policy->mld_mac_addr));
		}

		/* Traverse each TID-To-Link Mapping(TTLM) Policy Item send by Controller */
		foreach_iglist_item(ttlm, i5_ttlm_t, ttlm_policy->ttlm_list) {
			i5_ttlm_t *ttlm_found = NULL;

			/* Find STA MLD MAC in TTLM List in PolicyCofig */
			ttlm_found = i5DmTTLMPolicyFindSTAMLDMACinTTLM(
				&ttlm_policy_found->ttlm_list,
				ttlm->sta_mld_mac_addr);

			/* 1: Add mapping */
			if (I5_IS_TTLM_ADD(ttlm->linkmap_flag)) {
				/* If NOT Found */
				if (!ttlm_found) {
					/* Add TTLM Item to TTLM List in PolicyCofig */
					ttlm_found = ieee1905_add_ttlm_to_list(
						&ttlm_policy_found->ttlm_list,
						ttlm->linkmap_flag, ttlm->sta_mld_mac_addr,
						ttlm->linkmap_control, ttlm->presence_indicator,
						ttlm->switch_time, ttlm->expected_duration,
						ttlm->linkmap);
				/* If Found */
				} else {
					WBD_ERROR("TTLM Item : PEER MLD["MACDBG"] Already Exists\n",
						MAC2STRDBG(ttlm->sta_mld_mac_addr));
				}

			/* 0: Remove mapping */
			} else {
				/* If NOT Found */
				if (!ttlm_found) {
					WBD_ERROR("TTLM Item : PEER MLD["MACDBG"] NOT Exists\n",
						MAC2STRDBG(ttlm->sta_mld_mac_addr));
				/* If Found */
				} else {
					WBD_INFO("Removed TID-To-Link Mapping Item for "
						"PEER MLD["MACDBG"]\n",
						MAC2STRDBG(ttlm->sta_mld_mac_addr));
					/* Remove TID-To-Link Mapping Item fm PolicyCofig */
					ieee1905_glist_delete(&ttlm_policy_found->ttlm_list,
						(dll_t *)ttlm_found);
					free(ttlm_found);
					ttlm_found = NULL;
				}
			}
		}
	}

	/* STEP 2 : Sanitization of PolicyCofig */
	/* Traverse each TID-To-Link Mapping(TTLM) Policy Item in PolicyConfig */
	foreach_safe_iglist_item(ttlm_policy, i5_ttlm_policy_t, policy->ttlm_policy_list,
		next_p) {

		/* Fetch next item, before any continue */
		next_p = ((i5_ttlm_policy_t *)dll_next_p((dll_t*)(ttlm_policy)));

		/* IF TTLM Policy Item has no TTLM Items, Remove Stale Policy Item */
		if (ttlm_policy->ttlm_list.count == 0) {
			WBD_INFO("Removed TID-To-Link Mapping POLICY Item for "
				"MLD["MACDBG"]\n", MAC2STRDBG(ttlm_policy->mld_mac_addr));
			/* Remove TID-To-Link Mapping Policy Item fm PolicyCofig */
			ieee1905_glist_delete(&policy->ttlm_policy_list,
				(dll_t *)ttlm_policy);
			free(ttlm_policy);
			ttlm_policy = NULL;
		}
	}

end:
	WBD_EXIT();
	return ret;
}

/* Got Service Prioritization Request Message. Process it. */
static void
wbd_ieee1905_process_serv_prio_req_msg_cb(i5_serv_prio_req_msg_t *in_sp_req,
	unsigned char *neighbor_al_mac)
{
	i5_serv_prio_rule_t *serv_prio_rule = NULL;
	i5_qosmgmt_desc_t *qosmgmt_desc = NULL;
	i5_ttlm_policy_t *ttlm_policy = NULL;
	ieee1905_glist_t *serv_prio_rule_list = (&in_sp_req->serv_prio_rule_list);
	ieee1905_glist_t *qosmgmt_desc_list = (&in_sp_req->qosmgmt_desc_list);
	ieee1905_glist_t *ttlm_policy_list = (&in_sp_req->ttlm_policy_list);
	WBD_ENTER();

	WBD_INFO("Agent Received Service Prioritization Request Message from "MACF"\n",
		ETHERP_TO_MACF(neighbor_al_mac));

	/* Check if Valid, Service Prioritization Rule Items are Avalilable */
	foreach_iglist_item(serv_prio_rule, i5_serv_prio_rule_t, *serv_prio_rule_list) {

		WBD_INFO("Agent Process Service Prioritization Rule : Rule_ID[%d] "
			"Rule_OperationFlag[0x%02x] Rule_Precedence[0x%02x] "
			"Rule_Output[0x%02x] Rule_Flag[0x%02x]\n", serv_prio_rule->rule_id,
			serv_prio_rule->rule_operation_flag, serv_prio_rule->rule_precedence,
			serv_prio_rule->rule_output, serv_prio_rule->rule_flag);
	}

	/* Check if Valid, DSCP Mapping Table is Avalilable */
	if (in_sp_req->dscp_pcp_map.is_valid) {

		int iter_dscp = 0;
		WBD_INFO("Agent Process DSCP <=> PCP Mapping Table : \n");

		for (iter_dscp = 0; iter_dscp < MAP_DSCP_PCP_MAP_SIZE; iter_dscp++) {

			WBD_INFO("DSCP[0x%02x] <=> PCP[0x%02x]\n",
				iter_dscp, in_sp_req->dscp_pcp_map.pcp_to_dscp[iter_dscp]);
		}

		/* Set qosmapie NVRAM String from DSCP Mapping Table */
		wbd_slave_process_dscp_mapping_table(in_sp_req->dscp_pcp_map.pcp_to_dscp);
	}

	/* Check if Valid, QoS Management Descriptor Items are Avalilable */
	foreach_iglist_item(qosmgmt_desc, i5_qosmgmt_desc_t, *qosmgmt_desc_list) {

		WBD_INFO("Agent Process QoS Management Descriptor : QMID[%d] "
			"BSSID["MACDBG"] STA_MAC["MACDBG"] "
			"Descriptor_Len[%d] Descriptor_Type[%s]\n",
			qosmgmt_desc->qm_id, MAC2STRDBG(qosmgmt_desc->bssid),
			MAC2STRDBG(qosmgmt_desc->client_mac), qosmgmt_desc->descriptor_len,
			WBD_DESC_TYPE_STR(qosmgmt_desc->descriptor));
		if (WBD_MSGLEVL_DEBUG_ENAB) {
			prhex("Agent Received QoS Management Descriptor",
				qosmgmt_desc->descriptor, qosmgmt_desc->descriptor_len);
		}

		/* If QoS Management Descriptor is of Type MSCS */
		if (WBD_IS_DESC_TYPE_MSCS(qosmgmt_desc->descriptor)) {

			/* Send IPC Command Fm Agent to Local QMD : WBD_TO_QMD_MSCS_SUCCESS */
			wbd_slave_send_qmd_ipc_mscs_success(qosmgmt_desc);

		/* If QoS Management Descriptor is of Type SCS */
		} else if (WBD_IS_DESC_TYPE_SCS(qosmgmt_desc->descriptor)) {

			/* Send IPC Command Fm Agent to Local QMD : WBD_TO_QMD_SCS_SUCCESS */
			wbd_slave_send_qmd_ipc_scs_success(qosmgmt_desc_list);

			/* All SCS Descriptors taken care in above API, so skip */
			break;

		/* If QoS Management Descriptor is of Type QoSMgmt Element */
		} else if (WBD_IS_DESC_TYPE_QOSMGMT(qosmgmt_desc->descriptor)) {

			/* Send IPC Fm Agent to Local QMD : WBD_TO_QMD_DSCP_POLICY_UPDATE */
			wbd_slave_send_qmd_ipc_dscp_policy_update(qosmgmt_desc_list);

			/* All QoSMgmt Element Descriptors taken care in above API, so skip */
			break;

		}
	}

	/* Check if Valid, TID-To-Link Mapping Policy Items are Avalilable */
	foreach_iglist_item(ttlm_policy, i5_ttlm_policy_t, *ttlm_policy_list) {

		/* Agent Store TID-To-Link Mapping(TTLM) Policy in PolicyConfig */
		(void)wbd_slave_store_ttlm_policy(ttlm_policy_list);

		/* Agent Applies TID-To-Link Mapping(TTLM) Policy from PolicyConfig */
		(void)wbd_slave_apply_ttlm_policy();

		/* All TID-To-Link Mapping Policy Items taken care in above API, so skip */
		break;
	}

	WBD_EXIT();
}

/* Callback function to get affiliated AP metrics */
static int
wbd_ieee1905_get_affiliated_ap_metric_cb(i5_dm_bss_type *i5_bss)
{
	WBD_DEBUG("Callback function to get affiliated AP Metrics for BSS "MACF"\n",
		ETHERP_TO_MACF(i5_bss->BSSID));

	return wbd_blanket_util_get_affiliated_ap_metrics(i5_bss);
}

/* Callback function to set Disabled Subchannel Bitmap(puncturing a channel) */
static int
wbd_ieee1905_set_dissubchan(i5_dm_interface_type *i5_ifr, ieee1905_eht_op_type *EHTOp)
{
	WBD_DEBUG("Callback function to set Disabled Subchannel Bitmap on IFR "MACF"\n",
		ETHERP_TO_MACF(i5_ifr->InterfaceId));

	return wbd_slave_set_dissubchan(i5_ifr, EHTOp);
}

/* Callback function to get EHT Operations fields */
static int
wbd_ieee1905_get_eht_operations(i5_dm_interface_type *i5_ifr, ieee1905_eht_op_type *EHTOp)
{
	WBD_DEBUG("Callback function to Get EHT Operations fields for IFR "MACF"\n",
		ETHERP_TO_MACF(i5_ifr->InterfaceId));

	return blanket_fill_eht_operation(i5_ifr->ifname, i5_ifr->chanspec, EHTOp);
}

/* Initialize ieee 1905 module */
static void
wbd_slave_register_ieee1905_callbacks(ieee1905_call_bks_t *cbs)
{
	cbs->steer_req = wbd_ieee1905_steer_request_cb;
	cbs->block_unblock_sta_req = wbd_ieee1905_block_unblock_sta_request_cb;
	cbs->prepare_channel_pref = wbd_ieee1905_prepare_channel_pref_cb;
	cbs->recv_chan_selection_req = wbd_ieee1905_recv_chan_selection_request_cb;
	cbs->send_opchannel_rpt = wbd_ieee1905_send_opchannel_report_cb;
	cbs->set_tx_power_limit = wbd_ieee1905_set_tx_power_limit_cb;
	cbs->backhaul_link_metric = wbd_ieee1905_get_backhaul_link_metric_cb;
	cbs->interface_metric = wbd_ieee1905_get_interface_metric_cb;
	cbs->ap_metric = wbd_ieee1905_get_ap_metric_cb;
	cbs->assoc_sta_metric = wbd_ieee1905_get_assoc_sta_metric_cb;
	cbs->unassoc_sta_metric = wbd_ieee1905_get_unassoc_sta_metric_cb;
	cbs->device_init = wbd_ieee1905_device_init_cb;
	cbs->device_update = wbd_ieee1905_device_update_cb;
	cbs->device_deinit = wbd_ieee1905_device_deinit_cb;
	cbs->interface_init = wbd_ieee1905_interface_init_cb;
	cbs->interface_deinit = wbd_ieee1905_interface_deinit_cb;
	cbs->bss_init = wbd_ieee1905_bss_init_cb;
	cbs->bss_deinit = wbd_ieee1905_bss_deinit_cb;
	cbs->create_bss_on_ifr = wbd_ieee1905_create_bss_on_ifr_cb;
	cbs->get_interface_info = wbd_ieee1905_get_interface_info_cb;
	cbs->backhaul_steer_req = wbd_ieee1905_bh_steer_request_cb;
	cbs->beacon_metrics_query = wbd_ieee1905_beacon_metrics_query_cb;
	cbs->configure_policy = wbd_ieee1905_policy_configuration_cb;
	cbs->client_init = wbd_ieee1905_sta_added_cb;
	cbs->client_deinit = wbd_ieee1905_sta_removed_cb;
	cbs->ap_configured = wbd_ieee1905_ap_configured_cb;
	cbs->interface_chan_change = wbd_ieee1905_interface_chan_change_cb;
	cbs->ap_auto_config_resp = wbd_ieee1905_ap_auto_config_resp_cb;
	cbs->ap_auto_config_search_sent = wbd_ieee1905_ap_auto_config_search_sent;
	cbs->set_bh_sta_params = wbd_ieee1905_set_bh_sta_params;
	cbs->remove_and_deauth_sta_entry = wbd_ieee1905_remove_and_deauth_sta_cb;
	cbs->channel_scan_req = wbd_ieee1905_channel_scan_req_cb;
	cbs->process_cac_msg = wbd_ieee1905_process_cac_msg_cb;
	cbs->prepare_cac_complete = wbd_ieee1905_prepare_cac_complete_cb;
	cbs->prepare_cac_capabilities = wbd_ieee1905_prepare_cac_capability_cb;
	cbs->get_bh_sta_profile = wbd_ieee1905_get_bh_sta_profile_cb;
	cbs->mbo_assoc_disallowed = wbd_ieee1905_mbo_assoc_disallowed_cb;
	cbs->prepare_cac_status = wbd_ieee1905_prepare_cac_status;
	cbs->set_dfs_chan_clear = wbd_ieee1905_set_dfs_chan_clear_cb;
	cbs->get_primary_vlan_id = wbd_ieee1905_get_primary_vlan_id;
	cbs->dpp_cce_indication = wbd_ieee1905_dpp_cce_indication_cb;
	cbs->dpp_chirp_notification = wbd_ieee1905_dpp_chirp_notification_cb;
	cbs->dpp_proxied_encap = wbd_ieee1905_dpp_proxied_encap_cb;
	cbs->dpp_direct_encap = wbd_ieee1905_dpp_direct_encap_cb;
	cbs->get_dpp_config_req_obj = wbd_ieee1905_get_dpp_config_req_obj_cb;
	cbs->parse_dpp_config_resp_obj = wbd_ieee1905_parse_dpp_config_resp_obj_cb;
	cbs->encap_1905_eapol = wbd_ieee1905_encap_1905_eapol_cb;
	cbs->process_agentlist = wbd_ieee1905_process_agentlist_cb;
	cbs->notify_command = wbd_ieee1905_notify_command_cb;
	cbs->process_err_resp_msg = wbd_ieee1905_process_err_resp_msg_cb;
	cbs->process_serv_prio_req_msg = wbd_ieee1905_process_serv_prio_req_msg_cb;
	cbs->get_affiliated_ap_metric = wbd_ieee1905_get_affiliated_ap_metric_cb;
	cbs->set_dissubchan = wbd_ieee1905_set_dissubchan;
	cbs->get_eht_operations = wbd_ieee1905_get_eht_operations;
}

/* Initialize the blanket module */
static void
wbd_slave_init_blanket_module()
{
	blanket_module_info_t bkt_info;

	/* Initialize blanket module */
	bzero(&bkt_info, sizeof(bkt_info));
	bkt_info.msglevel = blanket_get_config_val_uint(NULL, NVRAM_BKT_MSGLEVEL,
		BKT_DEBUG_DEFAULT);
	blanket_module_init(&bkt_info);
}

/* Get Radio specific Wi-Fi 7 Agent capabilities of the given radio */
static int
wbd_slave_get_wifi7_radio_cap(char *ifname, ieee1905_wifi7_radio_caps_type *RadioMLDCaps)
{
	i5_dm_device_type *i5_self_dev = NULL;
	int ret = WBDE_OK;
	i5_dm_interface_type *i5_iter_ifr = NULL;
	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_self_dev, &ret);
	WBD_ASSERT_ARG(RadioMLDCaps, WBDE_INV_ARG);

	bzero(RadioMLDCaps, sizeof(*RadioMLDCaps));

	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {
		mld_records_type *APSTRRecords =
			&RadioMLDCaps->APSTRRecords[RadioMLDCaps->NumAPSTRRecords];
		mld_records_type *APEMLSRRecords =
			&RadioMLDCaps->APEMLSRRecords[RadioMLDCaps->NumAPEMLSRRecords];
		mld_records_type *bSTASTRRecords =
			&RadioMLDCaps->bSTASTRRecords[RadioMLDCaps->NumbSTASTRRecords];

		if (!I5_IS_IFR_WIRELESS(i5_iter_ifr->flags) ||
			(strcmp(i5_iter_ifr->ifname, ifname) == 0)) {
			continue;
		}

		/* If MLO is not enabled, Don't set the interface RadioMLDCaps */
		if (!I5_IS_IFR_MLO_ENAB(i5_iter_ifr->flags)) {
			continue;
		}

		//TODO: Get these values using iovar
		RadioMLDCaps->APMLDModeFlags |= IEEE1905_WiFi7_AP_STR_SUPPORT;
		RadioMLDCaps->APMLDModeFlags |= IEEE1905_WiFi7_AP_EMLSR_SUPPORT;
		RadioMLDCaps->bSTAMLDModeFlags |= IEEE1905_WiFi7_BSTA_STR_SUPPORT;

		//TODO: Check if the interface really supports MLO
		eacopy(i5_iter_ifr->InterfaceId, APSTRRecords->mac);
		APSTRRecords->FreqSep = 0;
		RadioMLDCaps->NumAPSTRRecords++;

		/* EMLSR records */
		eacopy(i5_iter_ifr->InterfaceId, APEMLSRRecords->mac);
		APEMLSRRecords->FreqSep = 0;
		RadioMLDCaps->NumAPEMLSRRecords++;

		if (!I5_IS_BSS_STA(i5_iter_ifr->mapFlags)) {
			continue;
		}
		eacopy(i5_iter_ifr->InterfaceId, bSTASTRRecords->mac);
		bSTASTRRecords->FreqSep = 0;
		RadioMLDCaps->NumbSTASTRRecords++;
	}

end:
	return ret;
}

/* Get Radio specific Wi-Fi 7 Agent capabilities of all radios */
int
wbd_slave_get_wifi7_all_radio_caps(void)
{
	int ret = WBDE_OK;
	i5_dm_device_type *i5_self_dev = NULL;
	i5_dm_interface_type *i5_iter_ifr = NULL;

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_self_dev, &ret);

	/* Go through each interface */
	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {
		if (!I5_IS_IFR_WIRELESS(i5_iter_ifr->flags)) {
			continue;
		}

		/* If MLO is not enabled, Don't set the interface RadioMLDCaps */
		if (!I5_IS_IFR_MLO_ENAB(i5_iter_ifr->flags)) {
			continue;
		}

		wbd_slave_get_wifi7_radio_cap(i5_iter_ifr->ifname,
			&i5_iter_ifr->RadioMLDCaps);
	}
end:
	return ret;
}

/* If vendors want to send/receive additional vendor specific TLVs in any agent messages, they can
 * register their functions here
 */
static void
wbd_slave_register_vendors()
{
	wbd_slave_vndr_brcm_register();
}

/* Try to open the Event FD and add it to scheduler */
static int
wbd_slave_create_event_fd(wbd_info_t *info)
{
	int ret = WBDE_OK;
	WBD_ENTER();

	/* Try to open the Event FD and add it to scheduler */
	info->event_fd = wbd_try_open_event_fd(EAPD_WKSP_WBD_UDP_SPORT, &ret);
	WBD_ASSERT_MSG("Failed to create event socket for all the events from driver\n");
	ret = wbd_add_fd_to_schedule(info->hdl, info->event_fd,
		info, wbd_slave_process_event_fd_cb);

end:
	WBD_EXIT();
	return ret;
}

/* Read nvram and configure the fw to update ieee1905 packet prio or not */
static void
wbd_slave_set_ieee1905_pkt_prio_enab(void)
{
	i5_dm_device_type *i5_self_dev = NULL;
	i5_dm_interface_type *i5_iter_ifr = NULL;
	int ret = WBDE_OK, enab;

	WBD_ENTER();

	WBD_SAFE_GET_I5_SELF_DEVICE(i5_self_dev, &ret);

	enab = blanket_get_config_val_int(NULL, NVRAM_IEEE1905_PKT_PRIO_ENAB, 1);

	foreach_i5glist_item(i5_iter_ifr, i5_dm_interface_type, i5_self_dev->interface_list) {
		if (!I5_IS_IFR_WIRELESS(i5_iter_ifr->flags)) {
			continue;
		}
		(void)blanket_set_ieee1905_pkt_prio_enab(i5_iter_ifr->ifname, enab);
	}

end:
	WBD_EXIT();
}

/* assoclist monitor timer callback */
static void
wbd_slave_assoclist_monitor_timer_cb(bcm_usched_handle *hdl, void *arg)
{
	wbd_blanket_util_monitor_assoclist();
}

/* Create the timer to monitor the assoclist */
static void
wbd_slave_create_assoclist_monitor_timer(wbd_info_t *info)
{
	int ret = WBDE_OK;
	WBD_ENTER();

	if (!info->wbd_slave->max.tm_assoclist_monitor) {
		WBD_INFO("Assoclist monitor is disabled\n");
		goto end;
	}

	ret = wbd_add_timers(info->hdl, info, WBD_SEC_MICROSEC(info->wbd_slave->max.tm_assoclist_monitor),
		wbd_slave_assoclist_monitor_timer_cb, 1);
	if (ret != WBDE_OK) {
		WBD_WARNING("Interval[%d] Failed to create assoclist monitor timer\n",
			info->wbd_slave->max.tm_assoclist_monitor);
		goto end;
	}

end:
	WBD_EXIT();
}

/* Complete the wbd_slave initialization as WLSSK restart completed */
static void
wbd_slave_init_after_restart_done(wbd_info_t *info)
{
	int ret = WBDE_OK, no_bh_at_bootup;
	ieee1905_call_bks_t cbs;
	i5_dm_interface_type *i5_ifr;
	ieee1905_config config;
	WBD_ENTER();

	bzero(&cbs, sizeof(cbs));

	wbd_slave_register_ieee1905_callbacks(&cbs);

	/* Read the VLAN(Traffic separation configuration */
	wbd_slave_read_vlan_config(&config);

	ret = ieee1905_module_init(info, MAP_MODE_FLAG_AGENT, 0, &cbs, &config);
	WBD_ASSERT();

	/* Initialize Hostapd Supplicant */
	ret = wbd_slave_init_hapd_supp(info);
	WBD_ASSERT();

	/* If the guest is enabled, clean the traffic separation policy which is loaded to
	 * local variable
	 */
	if (config.flags & I5_INIT_FLAG_TS_ACTIVE) {
		i5DmTSPolicyCleanup(&config.ts_policy_list);
	}

	/* Update the MAP flags in interface. This is required to check
	 * whether the interface is backhaul STA or not
	 */
	wbd_slave_update_map_flags_of_all_ifr();

	/* Validdate mld config on primary. Both mld0_ifnames and wlx_mld_unit should match */
	wbd_slave_validate_mld_config_on_primary();

	/* Get MLO configuration before handling bSTAs association. For MLO, WBD need to ensure that
	 * none of the affiliated STAs are getting disconnected
	 */
	wbd_slave_get_mlo_config();

	/* Handle the connected and disconnected backhaul STAs at boot up time. This is required
	 * bcoz there will not be any events coming from the firmware for the BSTAs which are
	 * already associated before WBD comes up
	 */
	wbd_slave_handle_bstas_on_boot();

	/* Initialize Slave */
	ret = wbd_init_slave(info);
	WBD_ASSERT();

	/* If multiple backhaul STA's connected, then choose the best one and disconnect all the
	 * othe BSTAs. This is to avoid STP switching between the BSTAs
	 */
	i5_ifr = wbd_slave_choose_best_bh_sta();
	if (i5_ifr) {
		wbd_slave_disconnect_all_bstas(NULL, i5_ifr);
		if (WBD_IS_MAP_CERT(info->flags)) {
			wbd_slave_force_tid2linkmap_for_cert(i5_ifr);
		}
	}

	wbd_slave_register_vendors();

	wbd_slave_get_wifi7_all_radio_caps();

	blanket_start_multiap_messaging();

	/* Enable RSSI based backhaul STA roam and set roam trigger. */
	wbd_slave_set_bh_sta_roam_state(1);

	wbd_slave_create_dpp_chirp_watchdog_timer(info);

	no_bh_at_bootup = blanket_get_config_val_int(NULL, NVRAM_MAP_BLOCK_BH_AT_BOOT_UP,
		WBD_DEF_BLOCK_BH_AT_BOOTUP);
	if (no_bh_at_bootup) {
		WBD_INFO("Blocking Backhaul bss and disabling fronthaul bss on bootup."
			" They will be restored when controller is detected\n");
		/* Block backhaul sta association to backhaul BSS */
		wbd_slave_block_unblock_backhaul_sta_assoc(0);
		/* Bring down all the fronthaul BSS if it is up */
		wbd_blanket_util_enable_disable_all_bss(0,
			IEEE1905_MAP_FLAG_FRONTHAUL);
	}

	wbd_slave_set_ieee1905_pkt_prio_enab();

	wbd_slave_create_add_associated_stas_timer(info);

	wbd_slave_create_assoclist_monitor_timer(info);

	info->wbd_slave->flags &= ~WBD_BKT_SLV_FLAGS_INITIALIZING;

	WBD_EXIT();
	return;

end:
	/* Exit Slave */
	WBD_INFO("Exiting the Slave\n");
	wbd_exit_slave(g_wbdinfo);
	WBD_INFO("WiFi Blanket Daemon End...\n");
}

/* Timer callback to check whether WLSSK restart done or not */
static void
wbd_slave_restart_done_wait_timeout(bcm_usched_handle *hdl, void *arg)
{
	int ret = WBDE_OK;
	wbd_info_t *info = (wbd_info_t*)arg;
	WBD_ENTER();

	/* Validate arg */
	WBD_ASSERT_ARG(arg, WBDE_INV_ARG);

	if (!(blanket_get_config_val_int(NULL, "_wlrestart_", 0))) {
		WBD_INFO("Restart Completed\n");
		wbd_remove_timers(info->hdl, wbd_slave_restart_done_wait_timeout, info);
		wbd_slave_init_after_restart_done(info);
	}

end:
	WBD_EXIT();
}

/* main entry point */
int
main(int argc, char *argv[])
{
	int ret = WBDE_OK;
	int map_mode;
	int wbd_slave_process_count = 0;
	char fname[WBD_MAX_BUF_256];

	/* wbd_slave process duplicate checking */
	if ((wbd_slave_process_count = proc_get_instance_count("wbd_slave")) > 1) {
		WBD_ERROR("wbd_slave process count=%d, already exist ... Aborting ..\n",
			wbd_slave_process_count);
		goto end;
	}

	/* Set Process Name */
	WBDSTRNCPY(g_wbd_process_name, "wbd_slave", sizeof(g_wbd_process_name));

	/* Copy and set file name */
	blanket_log_get_default_nvram_filename(fname, sizeof(fname));

	/* Filename exists remove to avoid duplication */
	if (remove(fname) != 0) {
		WBD_WARNING("Unable to delete %s: %s...\n", fname, strerror(errno));
	}

	map_mode = blanket_get_config_val_int(NULL, WBD_NVRAM_MULTIAP_MODE, MAP_MODE_FLAG_DISABLED);
	/* If agent is not supported exit the slave */
	if (!MAP_IS_AGENT(map_mode)) {
		WBD_WARNING("Multi-AP mode (%d) not configured as Agent...\n", map_mode);
		goto end;
	}

	WBD_INFO("Starting wbd_slave daemon...\n");

	/* Parse common cli arguments */
	wbd_parse_cli_args(argc, argv);

	/* Provide necessary info to debug_monitor for service restart */
	dm_register_app_restart_info(getpid(), argc, argv, NULL);

	wbd_slave_init_blanket_module();

	/* Allocate & Initialize the info structure */
	g_wbdinfo = wbd_info_init(&ret, NULL, FALSE);
	WBD_ASSERT();

	/* Allocate & Initialize Blanket Slave structure object */
	ret = wbd_ds_blanket_slave_init(g_wbdinfo);
	WBD_ASSERT();

	/* Create a repetitive timer of 1 second to check whether WLSSK restart done or not */
	ret = wbd_add_timers(g_wbdinfo->hdl, g_wbdinfo, WBD_SEC_MICROSEC(1),
		wbd_slave_restart_done_wait_timeout, 1);
	WBD_ASSERT();

	ret = wbd_slave_create_event_fd(g_wbdinfo);
	WBD_ASSERT();

	/* Enable signal handlers */
	signal(SIGTERM, wbd_signal_hdlr);
	signal(SIGINT, wbd_signal_hdlr);
	signal(SIGPWR, wbd_slave_tty_hdlr);

	/* Main loop which keeps on checking for the timers and fd's */
	wbd_run(g_wbdinfo->hdl);

end:
	/* Exit Slave */
	WBD_INFO("Exiting the Slave\n");
	wbd_exit_slave(g_wbdinfo);
	WBD_INFO("WiFi Blanket Daemon End...\n");

	return ret;
}
