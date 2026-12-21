#!/bin/sh
#
# WlGetDriverCfg.sh <WiFi interface name> <Band: 2|5|6> <Driver mode: nic|dhd>
#
# Copyright (C) 2026, Broadcom. All Rights Reserved.
#
# Permission to use, copy, modify, and/or distribute this software for any
# purpose with or without fee is hereby granted, provided that the above
# copyright notice and this permission notice appear in all copies.
#
# THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
# WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
# MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
# SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
# WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
# OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
# CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
#
#
# <<Broadcom-WL-IPTag/Dual>>
#
# $Id$

WLCMD=wl
DHDCMD=dhd
IFNAME="-e"
PRIM_IFNAME="-p"
MODE="dhd"
BAND="5"

show_help () {
	echo "Two input formats are supported by this script."
	echo "First one is for backward compatibility."
	echo "Second one to make it more user friendly, and developer friendly for future expansion."
	echo -e "\nFirst input format:"
	echo "Syntax: $0 <WiFi interface name> <Band: 2|5|6> <Driver mode: auto|nic|dhd>"
	echo "Example 1: $0 wl1 2 auto"
	echo "Example 2: $0 wl1 2 nic"
	echo "Example 3: $0 wl0 5 dhd"
	echo "Try \`$0 --help' for more information."

	echo -e "\nSecond input format:"
	echo "Syntax: $0 [-i ifname] [-b band] [-m mode] "
	echo "Options:"
	echo -e "\t-i ifname: Name of the WLAN driver interface. Default is wl0."
	echo -e "\t-m mode: Valid driver modes: auto|nic|dhd. Default is auto."
	echo -e "\t-b band: 2|5|6"
	exit
}

# $1 Heading
# $2 cmd to execute
display_cmd_op(){
	cmd="$2"
	echo "---------------------------------------------"
	echo -e "$1"
	echo "---------------------------------------------"
	$cmd |
	while IFS= read -r line
	do
		echo -e "\t""$line"
	done
	echo ""
}

driver_info () {
    echo "============================="
    echo "$PRIM_IFNAME Driver info"
    echo "============================="

    display_cmd_op "WLVERSION: $WLCMD $PRIM_IFNAME ver" "$WLCMD $PRIM_IFNAME ver"
    display_cmd_op "REVINFO: $WLCMD $PRIM_IFNAME revinfo" "$WLCMD $PRIM_IFNAME revinfo"
    display_cmd_op "DHDVERSION: $DHDCMD $PRIM_IFNAME version" "$DHDCMD $PRIM_IFNAME version"
    display_cmd_op "WLCAP: $WLCMD $PRIM_IFNAME cap" "$WLCMD $PRIM_IFNAME cap"
    display_cmd_op "UPTIME (sec): [System uptime] [sum of how much time each core spent idle] " "cat /proc/uptime"
}

# Help option
if [[ $# -eq 1 ]] && [[ $1 == "--help" ]]; then
	show_help
	exit 0
fi

OPT=$1
if [[ ${OPT:0:1} == - ]]; then
	VERSION=2
	IFNAME="-i wl0"
	while [[ $# -gt 0 ]]
	do
	key="$1"

	case $key in
		-a|-i|--interface)
		IFNAME="-i $2"
		PRIM_IFNAME=$IFNAME
		shift # past argument
		shift # past value
		;;
		-m|--mode)
		MODE="$2"
		shift # past argument
		shift # past value
		;;
		-b|--band)
		BAND="$2"
		shift # past argument
		shift # past value
		;;
		*)    # unknown option
		echo "Unknown Option $1"
		show_help
		exit 0;
	esac
	done

else
	if [ $# -eq 3 ]; then
		# Argument 1 is WiFi interface
		IFNAME="-i $1"
		PRIM_IFNAME=$IFNAME

		# Argument 2 is band
		BAND=$2
		if [[ $BAND != "2" ]] && [[ $BAND != "5" ]] && [[ $BAND != "6" ]] ; then
		echo "Invalid band!"
		show_help
		exit 0
		fi

		# Argument 3 is driver mode
		MODE=$3
		if [ $MODE = "auto" ]; then
			fwid=$($WLCMD $IFNAME ver | grep -c FWID)
			if [ $fwid = "1" ]; then
				MODE="dhd"
			else
				MODE="nic"
			fi
		fi

		if [[ $MODE != "nic" ]] && [[ $MODE != "dhd" ]]; then
		echo "Invalid driver mode!"
		show_help
		exit 0
		fi

		ifconfig $1 1>/dev/null 2>&1
		if [ $? != 0 ]; then
		echo "Invalid interface!"
		show_help
		exit 0
		fi
	fi
fi # end of input argument parsing

echo ""
echo ""
driver_info

# Overwrite msglevel
if [[ $IFNAME == $PRIM_IFNAME ]]; then
	WLMSGLVL=`$WLCMD $IFNAME msglevel | cut -d ' ' -f1`
	$WLCMD $IFNAME msglevel 0
	if [[ $MODE == "dhd" ]]; then
		DHDMSGLVL=`$DHDCMD $IFNAME msglevel | cut -d ' ' -f1`
		$DHDCMD $IFNAME msglevel 0
	fi
fi

echo ""
echo ""
echo "============================="
echo "$IFNAME WL config parameters"
echo "============================="
items="ack_ratio
	ack_ratio_depth
	acksupr_mac_filter
	allmulti
	ampdu
	ampdu_density
	ampdu_mpdu
	ampdu_rts
	amsdu
	ap
	ap_isolate
	apsta
	atim
	auth
	authresp_mac_filter
	bcn_rotate
	beacon_info
	bi
	bss
	bss_maxassoc
	bssid
	bssmax
	btc_mode
	chan_info
	chanim_mode
	chanim_sample_period
	chanim_stats
	channel
	chanspec
	chanspecs
	clmver
	closednet
	country
	cur_etheraddr
	cur_mcsset
	cur_rateset
	curppr
	cwmax
	cwmin
	desired_bssid
	dfs_postism
	dfs_preism
	dwds
	dyn_bwsw_params
	eap
	eap_restrict
	eht
	event_msgs
	event_msgs_ext
	fragthresh
	frameburst
	frameburst_override
	frameburst_per_ac
	frameburst_txop
	he
	hw_rxchain
	hw_txchain
	infra
	interference
	interference_override
	keep_ap_up
	ldpc_cap
	ldpc_tx
	leddc
	legacy_erp
	list_ie
	lrl
	mac
	macmode
	maxassoc
	maxscb
	mbss
	mbss_ign_mac_valid
	mcast_list
	mfp
	mimo_ps
	mimo_ss_stf
	min_txpower
	mode_reqd
	monitor_promisc_level
	mpc
	mrate
	msched
	msglevel
	mu_features
	mu_policy
	muinfo
	nar
	nar_transit_limit
	nmode
	nmode_protection_override
	noise_metric
	nrate
	obss_coex
	obss_dyn_bw
	obss_scan_params
	osen
	passive
	perm_etheraddr
	phy_afeoverride
	phy_lesi
	phy_rxiqest
	pkt_filter_list
	pkteng_cmd
	PM
	pm2_sleep_ret_ext
	pmkid_info
	prb_resp_timeout
	primary_key
	probe_resp_info
	probresp_block_sec
	probresp_mac_filter
	promisc
	protection_control
	prslimit
	pspretend_retry_limit
	radar
	radarargs
	rate
	rateset
	regulatory
	roam_delta
	roam_trigger
	rrm
	rtsthresh
	rx_amsdu_in_ampdu
	rxchain
	rxchain_pwrsave
	rxchain_pwrsave_enable
	rxchain_pwrsave_forced
	rxchain_pwrsave_ignore_legacy
	rxchain_pwrsave_min_rssi
	rxchain_pwrsave_pps
	rxchain_pwrsave_pps_exit
	rxchain_pwrsave_quiet_time
	rxchain_pwrsave_stas_assoc_check
	rxchain_pwrsave_trim_dfs_etsi
	rxchain_pwrsave_trim_wifi_lpi
	rxchain_pwrsave_trim_wifi_timeout
	sar_enable
	scan_channel_time
	scan_home_time
	scan_nprobes
	scan_passive_time
	scan_unassoc_time
	scansuppress
	scb_timeout
	sgi_rx
	sgi_tx
	shortslot
	smth_enable
	spatial_policy
	spect
	split_assoc_req
	srl
	stbc_rx
	stbc_tx
	tpc_mode
	twt_prestop
	twt_prestrt
	txbf
	txbf_bfe_cap
	txbf_bfr_cap
	txbf_imp
	txbf_mutimer
	txbf_rateset
	txchain
	txchain_pwr_offset
	txcore
	txcore_override
	txpwr
	txpwr_adj_est
	txpwr_percent
	txpwr1
	umsched
	vht_features
	vhtmode
	vlan_mode
	wdstimeout
	wepstatus
	wet
	wet_enab
	wme
	wme_ac_ap
	wme_ac_sta
	wme_apsd
	wme_bss_disable
	wme_noack
	wmf_bss_enable
	wnm_url
	wpa_auth
	wpa_cap
	wsec
	wsec_restrict"

for x in $items; do
  display_cmd_op "$WLCMD $PRIM_IFNAME $x" "$WLCMD $PRIM_IFNAME $x"
done

items="ssid"
for x in $items; do
  display_cmd_op "$WLCMD $IFNAME $x" "$WLCMD $IFNAME $x"
done

echo "============================="
echo "$IFNAME MLO config parameters"
echo "============================="
items="mld_unit mld_nlinks mlo_enable mlo_unit"

for x in $items; do
  display_cmd_op "$WLCMD $IFNAME $x" "$WLCMD $IFNAME $x"
done

items="info emlresp"

for x in $items; do
  display_cmd_op "$WLCMD $IFNAME mlo $x" "$WLCMD $IFNAME mlo $x"
done

echo "============================="
echo "$IFNAME EHT config parameters"
echo "============================="
items="enab features bssehtmode dissubchan"

for x in $items; do
  display_cmd_op "$WLCMD $PRIM_IFNAME eht $x" "$WLCMD $PRIM_IFNAME eht $x"
done

echo "============================="
echo "$IFNAME HE config parameters"
echo "============================="
items="cap enab features bsscolor color_collision dynfrag muedca peduration ppet range_ext rtsdurthresh"

for x in $items; do
  display_cmd_op "$WLCMD $PRIM_IFNAME he $x" "$WLCMD $PRIM_IFNAME he $x"
done

echo "============================="
echo "$IFNAME TAF config parameters"
echo "============================="
items="enable"

for x in $items; do
  display_cmd_op "$WLCMD $PRIM_IFNAME taf $x" "$WLCMD $PRIM_IFNAME taf $x"
done

echo "============================="
echo "$IFNAME LIFETIME config parameters"
echo "============================="
items="vi vo be bk"

for x in $items; do
  display_cmd_op "$WLCMD $PRIM_IFNAME lifetime $x" "$WLCMD $PRIM_IFNAME lifetime $x"
done

echo "============================="
echo "$IFNAME PKT FILTER config parameters"
echo "============================="
items="0 1"

for x in $items; do
  display_cmd_op "$WLCMD $PRIM_IFNAME pkt_filter_list $x" "$WLCMD $PRIM_IFNAME pkt_filter_list $x"
done

echo "============================="
echo "$IFNAME MSCHED config parameters"
echo "============================="
items="rucfg maxn"

for x in $items; do
  display_cmd_op "$WLCMD $PRIM_IFNAME msched $x" "$WLCMD $PRIM_IFNAME msched $x"
done

#
# This is not needed for 11ax
#

if [[ $BAND == "6" ]]; then
	items="6g_mrate 6g_rate"

	for x in $items; do
		display_cmd_op "$WLCMD $IFNAME $x" "$WLCMD $IFNAME $x"
	done

fi

if [[ $BAND == "5" ]]; then
	items="5g_mrate 5g_rate a_rate"

	for x in $items; do
		display_cmd_op "$WLCMD $IFNAME $x" "$WLCMD $IFNAME $x"
	done

fi

if [[ $BAND == "2" ]]; then
	items="2g_mrate
		2g_rate
		bg_rate
		bg_mrate
		gmode
		gmode_protection
		gmode_protection_control
		gmode_protection_override"

	for x in $items; do
		display_cmd_op "$WLCMD $IFNAME $x" "$WLCMD $IFNAME $x"
	done
fi

echo ""
echo ""
echo "---------------------"
echo "$IFNAME WL nvram_dump"
echo "---------------------"
wl $IFNAME nvram_dump

if [[ $MODE == "dhd" ]]; then

	echo ""
	echo ""
	echo "============================="
	echo "$IFNAME DHD config parameters"
	echo "============================="
	items="ap_isolate
		aspm
		assert_type
		block_ping
		cons
		db1_for_mb
		dconpoll
		dhcp_unicast
		dma_ring_indices
		dngl_isolation
		flow_prio_map
		fw_hang_report
		grat_arp
		ioctl_timeout
		ltrsleep_on_unload
		mcast_regen_bss_enable
		msi_sim
		op_mode
		proxy_arp
		ramsize
		ramstart
		rxbound
		sleep_allowed
		txbound
		txp_thresh
		wdtick
		wmf_bss_enable
		wmf_mcast_data_sendup
		wmf_ucast_igmp
		wmf_ucast_upnp"

	for x in $items; do
		display_cmd_op "$DHDCMD $PRIM_IFNAME $x" "$DHDCMD $PRIM_IFNAME $x"
	done

	echo "============================="
	echo "$IFNAME DHD pciecfgreg parameters"
	echo "============================="
	items="0xb4"

	for x in $items; do
		display_cmd_op "$DHDCMD $PRIM_IFNAME pciecfgreg $x" "$DHDCMD $PRIM_IFNAME pciecfgreg $x"
	done

fi

echo ""
echo ""
echo "-----------------------"
echo "NVRAM config parameters"
echo "-----------------------"
nvram show

#Qosmgmt config information
echo "============================="
echo "Qosmgmt config info $IFNAME"
echo "============================="
display_cmd_op "$WLCMD $IFNAME qosmgmt enable" "$WLCMD $IFNAME qosmgmt enable"

# restore msglevel
if [[ $IFNAME == $PRIM_IFNAME ]]; then
	$WLCMD $IFNAME msglevel $WLMSGLVL
	if [[ $MODE == "dhd" ]]; then
		$DHDCMD $IFNAME msglevel $DHDMSGLVL
	fi
fi
# Done
