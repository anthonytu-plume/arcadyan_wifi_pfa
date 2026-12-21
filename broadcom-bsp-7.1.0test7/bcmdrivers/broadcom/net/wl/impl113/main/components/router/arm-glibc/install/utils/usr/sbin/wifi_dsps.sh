#!/bin/sh
#
# WiFi Deep Sleep Power Save
# wifi_dsps.sh <WiFi interface name> <power_down|power_up>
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

# How this script works:
#   The gen_*_script functions (gen_powerup_script, gen_powerdown_script,
#   gen_pcie_bind_script, gen_mlo_override_script, gen_gpio_*_override,
#   gen_wifirf_*_override) do not perform any action themselves. Each one
#   echoes a chunk of shell code as text. That text is assembled and
#   appended to a per-interface state file, /tmp/wifi_dsps_<ifname>.powerup
#   or /tmp/wifi_dsps_<ifname>.powerdown, which is then executed with `sh`
#   further down in the main flow. Inside those echoed blocks, escaped
#   references (\$foo, \`cmd\`) are meant to be evaluated later, when the
#   generated script runs; unescaped references are evaluated immediately,
#   at generation time.
#
# Locking:
#   A single global lock file serializes power state operations across all
#   interfaces (see acquire_lock/release_lock).
#
# State files (per interface):
#   /tmp/wifi_dsps_<ifname>.powerdown  exists => power down requested/in progress
#   /tmp/wifi_dsps_<ifname>.powerup    exists => device is currently powered down
#   Removing .powerdown  => power up requested
#   Removing .powerup    => device is powered up
#
# Shell dialect: invoked via /bin/sh, but relies on bash-style [[ ]] tests
# and "function name()" definitions, so the target /bin/sh must be
# bash-compatible (e.g. busybox ash built with CONFIG_ASH_BASH_COMPAT, or
# bash itself) -- not a strict POSIX sh.

DSPS_INFO_FILE=/tmp/wldsps_info;
[[ -f $DSPS_INFO_FILE ]] && source $DSPS_INFO_FILE

# show_help <exit_code>: exit_code defaults to 1 (usage error); pass 0 for
# an explicitly requested --help so callers can tell the two cases apart.
show_help () {
	echo "Syntax: $0 <WiFi interface name> <power_down|power_up|mlo_radio_off|mlo_radio_on> [OPTIONs]"
	echo "options:"
	echo "  -d                 Enable debug message"
	echo "  --no_mlo_reconfig  Skip MLO role migration"
	echo "  --reg_count=<n>    Override reg_count used in gen_pcie_bind_script"
	exit ${1:-1}
}

debug=0
no_mlo_reconfig=0
no_pcie_unbind=0
reg_count_override=-1
options=3

# Help/command use error
if [[ $# -eq 1 ]] && [[ $1 == "--help" ]]; then
	show_help 0
fi

if [[ $# -gt $((options+2)) ]]; then
	echo "Invalid number of parameters! $#"
	show_help
fi

# Argument 1 is WiFi interface
# Argument 2 is operation: poweroff or poweron
ifname=$1
operation=$2

if [[ $# -gt 2 ]]; then
	shift 2
	for op in ${@}; do
		if [[ "$op" == "-d" ]]; then
			debug=1
		elif [[ "$op" == "--no_mlo_reconfig" ]]; then
			no_mlo_reconfig=1
		elif [[ "$op" == --reg_count=* ]]; then
			reg_count_override="${op#--reg_count=}"
		else
			echo "Invalid parameters! $op"
			show_help
		fi
	done
fi

if [[ ! "$ifname" =~ "wl" ]] ; then
	show_help
fi

if [[ $operation != "power_down" ]] &&
   [[ $operation != "power_up" ]] &&
   [[ $operation != "mlo_radio_off" ]] &&
   [[ $operation != "mlo_radio_on" ]] ; then
	show_help
fi

#Script/Platform customization
#For CMWIFI platforms:
#       device tree/linux control voltage regulators
#       no user level programming required.
#For BCARouter platforms:
#       device tree/linux control voltage regulators is TBD
#       use below customization to add user level control
#       e.g.
#       4912 reworked reference -
#       gpio 5 controls pcie0
#       gpio 4 controls pcie1, pcie2
#       no gpio control/radio connected pcie3
#       Note: gpio is reserved for alternate purpose,
#       the export of gpio will fail

function debug_print_mlo_state()
{
	if [[ $debug -eq 1 ]] ; then
		echo "curr_mlo_config $curr_mlo_config"
		echo "mlo_map_if $mlo_map_if"
		echo "mlo_wl0 $mlo_wl0"
		echo "mlo_wl1 $mlo_wl1"
		echo "mlo_wl2 $mlo_wl2"
		echo "mlo_wl3 $mlo_wl3"
	fi
}

#__init
function __init()
{
	wifi_list="wl0 wl1 wl2 wl3";
	model=`cat /sys/firmware/devicetree/base/model`
	gpio_num_pci0=NA
	gpio_num_pci1=NA
	gpio_num_pci2=NA
	gpio_num_pci3=NA
	WIFI_DSPS_INFO_FILE="/tmp/.wifi_dsps_info"
	DM_DIR=/tmp/dm
	# device tree for different platform may be different
	# BSP may set PCIE_NET_BASE from calling script.
	if [[ -z $PCIE_NET_BASE ]]; then
		if [[ -d /sys/devices/platform/ubus-bus ]]; then
			PCIE_NET_BASE=/sys/devices/platform/ubus-bus
			PCIE_NODE_DEPTH=6
			PCIE_BUS_DEPTH=7
		else
			PCIE_NET_BASE=/sys/devices/platform
			PCIE_NODE_DEPTH=5
			PCIE_BUS_DEPTH=6
		fi
	fi
	PCIE_DEV_PATH=${PCIE_NET_BASE}/*pcie*/pci*/*/*/net
	VPCIE_DEV_PATH=${PCIE_NET_BASE}/*vpcie*/pci*/*/net

	if [[ "$model" =~ Broadcom-v8A ]]; then
		model=BCARouter
		board=`cat /sys/firmware/devicetree/base/uboot_env | grep board | cut -d= -f2`
		BRCM_PCI_DRV=bcm-pcie
		wl_mlo_config=`nvram kget wl_mlo_config`
	elif [[ "$model" =~ 339 ]]; then
		model=CMWIFI
		PS_OPTIONS="-aef"
		BRCM_PCI_DRV=brcm-pcie
		if  [ ! -e "/sys/bus/platform/drivers/${BRCM_PCI_DRV}" ] ; then
		# 3390/3392/33940/33941 releases have driver path exported as brcm-pci
			BRCM_PCI_DRV=brcm-pci
		fi
		wl_mlo_config=`nvram get wl_mlo_config`
	else
		#echo "Warning:model=${model}, assuming BCARouter platform"
		model=BCARouter
		BRCM_PCI_DRV=bcm-pcie
		wl_mlo_config=`nvram kget wl_mlo_config`
	fi

	if  [ ! -e "${WIFI_DSPS_INFO_FILE}" ] ; then
		echo "model=$model" > ${WIFI_DSPS_INFO_FILE}
		wl0_gpio=$(get_gpio_num wl0)
		wl1_gpio=$(get_gpio_num wl1)
		wl2_gpio=$(get_gpio_num wl2)
		wl3_gpio=$(get_gpio_num wl3)
		# cache gpio mapping for future use
		echo "GPIO for wl0=${wl0_gpio}" >> ${WIFI_DSPS_INFO_FILE}
		echo "GPIO for wl1=${wl1_gpio}" >> ${WIFI_DSPS_INFO_FILE}
		echo "GPIO for wl2=${wl2_gpio}" >> ${WIFI_DSPS_INFO_FILE}
		echo "GPIO for wl3=${wl3_gpio}" >> ${WIFI_DSPS_INFO_FILE}
	fi

	# Radio powerup/down with MLO overrides support

	mlo_wl0="-1"; mlo_wl1="-1"; mlo_wl2="-1"; mlo_wl3="-1";

	if [[ ! -z "$wl_mlo_config" ]] ; then
		map_mlo_unit=0
		repl_map_mlo_unit=1
		mlo_dflt_map_if=""
		mlo_repl_map_if=""
		unit=0
		for mlo_unit in $wl_mlo_config; do
			if [[ "$mlo_unit" -eq "$map_mlo_unit" ]] ; then
				mlo_dflt_map_if="wl${unit}"
			elif [[ "$mlo_unit" -eq "$repl_map_mlo_unit" ]] ; then
				mlo_repl_map_if="wl${unit}"
			fi
			unit=$((unit+1))
		done

		if [[ $debug -eq 1 ]] ; then
			echo "mlo_dflt_map_if $mlo_dflt_map_if"
			echo "mlo_repl_map_if $mlo_repl_map_if"
		fi

		if [[ "$mlo_dflt_map_if" != "" ]] && [[ "$mlo_repl_map_if" != "" ]] ; then
			dflt_map_config=$wl_mlo_config
			repl_map_config=""
			unit=0
			for mlo_unit in $wl_mlo_config; do
				name="wl${unit}"
				if [[ ! $unit -eq 0 ]] ; then
					repl_map_config=$repl_map_config" "
				fi
				if [[ "$name" == "$mlo_dflt_map_if" ]] ; then
					repl_map_config=$repl_map_config"$repl_map_mlo_unit"
				elif [[ "$name" == "$mlo_repl_map_if" ]] ; then
					repl_map_config=$repl_map_config"$map_mlo_unit"
				else
					repl_map_config=$repl_map_config"$mlo_unit"
				fi
				unit=$((unit+1))
			done

			if [[ $debug -eq 1 ]] ; then
				echo "dflt_map_config $dflt_map_config"
				echo "repl_map_config $repl_map_config"
			fi

			if [[ -e "/proc/mlo_ipc/mlo_config" ]] ; then
				curr_mlo_config=`cat /proc/mlo_ipc/mlo_config`
			else
				curr_mlo_config=$wl_mlo_config
			fi
			mlo_map_if=""
			unit=0
			for mlo_unit in $curr_mlo_config; do
				[[ $unit -eq 0 ]] && mlo_wl0=$mlo_unit
				[[ $unit -eq 1 ]] && mlo_wl1=$mlo_unit
				[[ $unit -eq 2 ]] && mlo_wl2=$mlo_unit
				[[ $unit -eq 3 ]] && mlo_wl3=$mlo_unit
				[[ "$mlo_unit" -eq "0" ]] && mlo_map_if="wl${unit}"
				unit=$((unit+1))
			done

			debug_print_mlo_state

			if [[ "$mlo_map_if" != "" ]] ; then
				hapd_mlo_config=""
				pid_hapd=`pidof hostapd`
				if [[ "${pid_hapd}" != "" ]] ; then
					# link_id=0 is the config line for the MLO default (anchor) link
					hapd_mlo_config=`hostapd_cli -i ${mlo_map_if} mlo_config | grep link_id=0`
				fi
				if [[ $debug -eq 1 ]] ; then
					if [[ "${hapd_mlo_config}" != "" ]] ; then
						echo "hapd_mlo_config exist"
					else
						echo "hapd_mlo_config not exist"
					fi
				fi

				supplicant_mlo_config=""
				pid_supplicant=`pidof wpa_supplicant`
				if [[ "${pid_supplicant}" != "" ]] && [[ -e /var/run/wpa_supplicant ]]; then
					supplicant_mlo_config=`wpa_cli -i ${mlo_map_if} mlo_config | grep link_id=0`
				fi
				if [[ $debug -eq 1 ]] ; then
					if [[ "${supplicant_mlo_config}" != "" ]] ; then
						echo "supplicant_mlo_config exist"
					else
						echo "supplicant_mlo_config not exist"
					fi
				fi
			fi
		fi

		if [[ $no_mlo_reconfig -eq 0 ]] ; then
			mlo_reconfig_disabled=`cat /proc/mlo_ipc/disable_reconfig 2> /dev/null`
			if [[ "${mlo_reconfig_disabled}" == "1" ]] ; then
				no_mlo_reconfig=1
			fi
		fi
		if [[ $debug -eq 1 ]] ; then
			echo "no_mlo_reconfig $no_mlo_reconfig"
		fi
	fi
}

function get_gpio_num()
{
	gpio=`cat /tmp/.wifi_dsps_info | grep GPIO | grep $1| cut -d= -f2`
	if [[ -z $gpio ]] ; then
		pci_bus=`ls -Ld ${PCIE_DEV_PATH}/${1} 2> /dev/null\
			| cut -d '/' -f ${PCIE_BUS_DEPTH} | cut -d ':' -f 1  | sed s/000//`
		if [[ -z $pci_bus ]] ; then
			gpio=NA
		elif [[ $pci_bus == "pci0" ]] ; then
			gpio=${gpio_num_pci0}
		elif [[ $pci_bus == "pci1" ]] ; then
			gpio=${gpio_num_pci1}
		elif [[ $pci_bus == "pci2" ]] ; then
			gpio=${gpio_num_pci2}
		elif [[ $pci_bus == "pci3" ]] ; then
			gpio=${gpio_num_pci3}
		fi
	fi
	echo $gpio
}

WIFI_DSPS_LOCK_FILE="/tmp/.wifi_dsps_lock"
function acquire_lock()
{
	while [[ -e ${WIFI_DSPS_LOCK_FILE} ]]
	do
		sleep 1
	done

	#busybox: touch <file> not available
	echo "Locking for $ifname" > ${WIFI_DSPS_LOCK_FILE}
}

function release_lock()
{
	rm -f $WIFI_DSPS_LOCK_FILE
}

function get_wifirf_vreg()
{
	busid=`ls -Ld ${PCIE_DEV_PATH}/${1} | cut -d '/' -f ${PCIE_BUS_DEPTH} | cut -d ':' -f 1 | sed s/pci000//g`
	echo wifirf${busid}pwr
}

function gen_wifirf_powerup_override()
{
	if [[ "$model" =~ CMWIFI ]]; then
		wifirf=$(get_wifirf_vreg $ifname)
		echo "
			if [ -e /proc/driver/wrfpwr/cmd ]; then
				echo regpwrcntrl ${wifirf} enable > /proc/driver/wrfpwr/cmd;
			fi;
		"
	fi
}

function gen_wifirf_powerdown_override()
{
	if [[ "$model" =~ CMWIFI ]]; then
		wifirf=$(get_wifirf_vreg $ifname)
		echo "
			if [ -e /proc/driver/wrfpwr/cmd ]; then
				echo regpwrcntrl ${wifirf} disable > /proc/driver/wrfpwr/cmd;
			fi;
		"
	fi
}

function get_pcie_devaddr()
{
	if ls ${VPCIE_DEV_PATH}/${1} >/dev/null 2>&1; then
		devpath=${VPCIE_DEV_PATH}
	else
		devpath=${PCIE_DEV_PATH}
	fi
	devaddr=`ls -Ld $devpath/${1} | cut -d '/' -f ${PCIE_NODE_DEPTH}`
	echo $devaddr
}

function gen_gpio_powerup_override()
{
	if [[ "$model" =~ BCARouter ]]; then
		gpio_num=$(get_gpio_num $1)
		if [[ $gpio_num != "NA" ]]; then
			echo "
				if [ -e /sys/class/gpio/gpio${gpio_num}/value ]; then
					echo 1 >  /sys/class/gpio/gpio${gpio_num}/value;
				fi;
			"
		fi
	fi
}

function gen_gpio_powerdown_override()
{
	gpio_num=$(get_gpio_num $1)
	COND="[[ TRUE ]] "
	if [[ "$model" =~ BCARouter ]] &&
	   [[ $gpio_num != "NA" ]]; then
		if  [[ "$gpio_num" == $(get_gpio_num "wl0") ]]; then
			COND=" ${COND} && [[ -e /tmp/wifi_dsps_wl0.powerdown ]]"
		fi
		if  [[ "${gpio_num}" == $(get_gpio_num "wl1") ]]; then
			COND="${COND} && [[ -e /tmp/wifi_dsps_wl1.powerdown ]] "
		fi
		if  [[ "${gpio_num}" == $(get_gpio_num "wl2") ]]; then
			COND="${COND}  && [[ -e /tmp/wifi_dsps_wl2.powerdown ]]"
		fi
		echo "
			if ${COND} ; then
				echo ${gpio_num} > /sys/class/gpio/export;
				if [ -e /sys/class/gpio/gpio${gpio_num}/value ]; then
					echo out > /sys/class/gpio/gpio${gpio_num}/direction;
					echo 0 >  /sys/class/gpio/gpio${gpio_num}/value;
				fi
			fi;
		"
	fi
}

function get_hostapd_pid()
{
	local ifname=$1
	for pid in `pidof hostapd`;
	do
		match=`cat /proc/${pid}/cmdline  | awk '{printf $1 " " }'|grep $ifname;`
		if [[ ! -z "${match}" ]] ; then
			echo $pid
		fi
	done
}

function get_mlo_ap_config()
{
# no associative array support in busybox, use switch-case
	case "$1" in
		"wl0")
			echo ${mlo_wl0}
			;;
		"wl1")
			echo ${mlo_wl1}
			;;
		"wl2")
			echo ${mlo_wl2}
			;;
		"wl3")
			echo ${mlo_wl3}
			;;
		*)
			echo -1
			;;
	esac
}

# any MLO AAP excluding the input ifname is power-up
function any_other_mlo_aap_is_up()
{
	exclude=$1
	for name in $wifi_list; do
		if [[ "$exclude" != "$name" ]]; then
			is_mlo=$(get_mlo_ap_config $name)
			if [[ ! -e "/tmp/wifi_dsps_${name}.powerdown" ]] &&
				[[ ! "$is_mlo" -eq "-1" ]] &&
				[[ ! "$is_mlo" -eq "$map_mlo_unit" ]]; then
				echo "yes"
				return
			fi
		fi
	done

	echo "no"
}

function update_mlo_unit()
{
	if [[ ! -e "/proc/mlo_ipc/mlo_config" ]]; then
		return
	fi

	curr_mlo_config=`cat /proc/mlo_ipc/mlo_config`

	mlo_map_if="wl"
	unit=0
	for mlo_unit in $curr_mlo_config; do
		[[ "$unit" -eq "0" ]] && mlo_wl0=$mlo_unit
		[[ "$unit" -eq "1" ]] && mlo_wl1=$mlo_unit
		[[ "$unit" -eq "2" ]] && mlo_wl2=$mlo_unit
		[[ "$unit" -eq "3" ]] && mlo_wl3=$mlo_unit
		[[ "$mlo_unit" -eq "0" ]] && mlo_map_if=$mlo_map_if"$unit"
		unit=$((unit+1))
	done

	debug_print_mlo_state
}

#
# gen_mlo_override_script - Generate the MLO inter-AP dependency handler
#
# MLO has inter-ap dependency during power down, up operation for driver bind, radio config.
# This generates one shell script (written once to /tmp/wifi_dsps_mlo.override) with a
# case-like dispatch on $1, covering the hooks: pre_powerdown_map, pre_powerdown,
# mlo_config_restart, post_powerdown_dflt_map, pre_powerup, post_powerup.
# References below that are escaped (\$foo) are deferred to when that script runs;
# unescaped ones (none in this function) would be evaluated now, at generation time.
#
# NOTE: the caller collects this function's output with $(...) and appends it via
# an UNQUOTED `echo ${mlo_override} >> ...`, which word-splits the whole script onto
# one physical line before writing it out. Do not put "#" comments inside the heredoc
# below -- on that joined line, a "#" would comment out everything after it, including
# the matching done/fi keywords, breaking the generated script. Put any explanation here
# instead:
#   - wnm_bsstrans_req 8 10 0 0: reqmode=8 is the 802.11v BSS Termination Included bit,
#     tbtt=10, dur=0, unicast=0 (broadcast to all associated stations).
#   - mld_unit == 255 is BSSCFG_MLD_UNIT_INVALID (main/src/wl/sys/wlc_bsscfg.h):
#     the MLO link has been removed.
#   - mlc_state == 6 is mlc_state_sync_e (main/src/include/mlc_lib.h): driver UMAC
#     synced with all peer UMACs.
#   - "apsta 1" means the radio is running in AP-STA (repeater uplink) mode.
#
function gen_mlo_override_script()
{
	cat <<-MLO_OVERRIDE_EOF
		if [[ \${1} == pre_powerdown_map ]] ; then
			mlo_map_if=\${2};
			ml_reconfig=\${3};
			shift 3;
			for wlif in \${@}; do
				wl -i \${wlif} wnm_bsstrans_req 8 10 0 0;
			done;
			if [[ "\${ml_reconfig}" == "update" ]] ; then
				wl -p block_probe 1;
			fi;
			wl -i \${mlo_map_if} mlo_deauth_all 1;
			sleep 2;
		fi;

		if [[ \${1} == pre_powerdown ]] ; then
			ifname=\${2};
			mlo_map_if=\${3};
			if [[ \${ifname} != \${mlo_map_if} ]] ; then
				shift 3;
				for wlif in \${@}; do
					wl -i \${wlif} mlo del_link 1;
					timeout=3;
					for i in \$(seq 1 \${timeout}); do
						mld_unit=\`wl -i \${wlif} mld_unit | cut -d " " -f 1\`;
						if [[ "\${mld_unit}" == "" ]] || [[ "\${mld_unit}" -eq "255" ]]; then
							break;
						fi;
						sleep 1;
					done;
				done;
			fi;
			wl -i \${ifname} mlo_down;
		fi;

		if [[ \${1} == mlo_config_restart ]] ; then
			orig_mlo_map_if=\${2};
			new_mlo_map_if=\${3};
			mlo_config=\${4};
			hapd_mlo_config=\${5};
			supplicant_mlo_config=\${6};
			wl -i \${orig_mlo_map_if} mlo_down;
			echo "\${mlo_config}" > /proc/mlo_ipc/mlo_config;
			if [[ "\${hapd_mlo_config}" != "" ]] ; then
				hostapd_cli -i \${new_mlo_map_if} mlo_reconfig "\${mlo_config}";
			fi;
			if [[ "\${supplicant_mlo_config}" != "" ]] && [[ -e /var/run/wpa_supplicant ]]; then
				wpa_cli -i \${new_mlo_map_if} mlo_reconfig "\${mlo_config}";
			fi;
			wl -i \${new_mlo_map_if} mlo_up;
			wl -p block_probe 0;
		fi;

		if [[ \${1} == post_powerdown_dflt_map ]] ; then
			new_mlo_map_if=\${2};
			mlo_config=\${3};
			hapd_mlo_config=\${4};
			supplicant_mlo_config=\${5};
			echo "\${mlo_config}" > /proc/mlo_ipc/mlo_config;
			if [[ "\${hapd_mlo_config}" != "" ]] ; then
				hostapd_cli -i \${new_mlo_map_if} mlo_reconfig "\${mlo_config}";
			fi;
			if [[ "\${supplicant_mlo_config}" != "" ]] && [[ -e /var/run/wpa_supplicant ]]; then
				wpa_cli -i \${new_mlo_map_if} mlo_reconfig "\${mlo_config}";
			fi;
			timeout=3;
			for i in \$(seq 1 \${timeout}); do
				mlc_state=\`wl -i \${new_mlo_map_if} mlc_state | cut -d " " -f 1\`;
				if [[ "\${mlc_state}" == "" ]] || [[ "\${mlc_state}" -eq "6" ]]; then
					break;
				fi;
				sleep 1;
			done;
			sleep 1;
			wl -i \${new_mlo_map_if} mlo_up;
			wl -p block_probe 0;
		fi;

		if [[ \${1} == pre_powerup ]] ; then
			mlo_map_if=\${2};
			mlo_config=\${3};
			hapd_mlo_config=\${4};
			supplicant_mlo_config=\${5};
			wl -p block_probe 1;
			wl -i \${mlo_map_if} mlo_deauth_all 1;
			sleep 2;
			wl -i \${mlo_map_if} mlo_down;
			echo "\${mlo_config}" > /proc/mlo_ipc/mlo_config;
			if [[ "\${hapd_mlo_config}" != "" ]] ; then
				hostapd_cli -i \${mlo_map_if} mlo_reconfig "\${mlo_config}";
			fi;
			if [[ "\${supplicant_mlo_config}" != "" ]] && [[ -e /var/run/wpa_supplicant ]]; then
				wpa_cli -i \${mlo_map_if} mlo_reconfig "\${mlo_config}";
			fi;
		fi;

		if [[ \${1} == post_powerup ]] ; then
			ifname=\${2};
			timeout=3;
			for i in \$(seq 1 \${timeout}); do
				mlc_state=\`wl -i \${ifname} mlc_state | cut -d " " -f 1\`;
				if [[ "\${mlc_state}" == "" ]] || [[ "\${mlc_state}" -eq "6" ]]; then
					break;
				fi;
				sleep 1;
			done;
			sleep 1;
			wl -i \${ifname} mlo_up;
			wl -p block_probe 0;
			set_txrx_s2s=\`wl -i \${ifname} apsta | grep 1\`;
			if [[ ! -z "\${set_txrx_s2s}" ]]; then
				wl -i \${ifname} mlo_txrx_evntcmd_s2s 1;
			fi;
		fi;
	MLO_OVERRIDE_EOF
}

# mlo_powerdown_reconfig_check <ifname> - decide whether powering down <ifname>
# must trigger an MLO MAP role migration (dflt MAP -> repl MAP). Echoes "update"
# if migration is needed, "bypass" otherwise.
function mlo_powerdown_reconfig_check()
{
	local ifname=$1

	if [[ ! -e "/proc/mlo_ipc/mlo_config" ]]; then
		echo "bypass"
		return
	fi

	if [[ $no_mlo_reconfig -eq 1 ]]; then
		echo "bypass"
		return
	fi

	# no-op if the ifname is not dflt MAP
	if [[ ${ifname} != ${mlo_dflt_map_if} ]]; then
		echo "bypass"
		return
	fi

	# no-op if the ifname is dflt MAP but not current MAP (shall not happen)
	if [[ ${ifname} != ${mlo_map_if} ]]; then
		echo "bypass"
		return
	fi

	# no-op if the repl MAP is power-down
	if [[ -e "/tmp/wifi_dsps_${mlo_repl_map_if}.powerup" ]]; then
		echo "bypass"
		return
	fi

	# reconfig MLO if repl MAP and any AAP are up
	any_aap_up=$(any_other_mlo_aap_is_up ${mlo_repl_map_if})
	if [[ "${any_aap_up}" == "yes" ]]; then
		echo "update"
	else
		echo "bypass"
	fi
}

# mlo_pre_powerdown_override <ifname> [wlif...] - MLO teardown hook run before
# powering down <ifname>: disassociates clients, migrates the MAP role if needed,
# and tears down the MLO link, via /tmp/wifi_dsps_mlo.override.
function mlo_pre_powerdown_override()
{
	local ifname=$1
	shift;
	wlif_list=$@

	# no-op if MAP is in power-down state
	if [[ -e "/tmp/wifi_dsps_${mlo_map_if}.powerdown" ]]; then
		return
	fi

	# Send btm request with bss termination bit included followed by a disassoc so that
	# associated clients can start roam scan.
	if [[ ${ifname} == ${mlo_map_if} ]]; then
		need_mlo_reconfig=$(mlo_powerdown_reconfig_check ${ifname})
		sh ${DEBUG_SCR} /tmp/wifi_dsps_mlo.override pre_powerdown_map ${ifname} ${need_mlo_reconfig} ${wlif_list}
	fi

	if [[ $no_pcie_unbind -eq 1 ]]; then
		need_mlo_reconfig=$(mlo_powerdown_reconfig_check ${ifname})
		echo "need_mlo_reconfig ${need_mlo_reconfig}"
		if [[ "${need_mlo_reconfig}" == "update" ]]; then
			sh ${DEBUG_SCR} /tmp/wifi_dsps_mlo.override mlo_config_restart ${mlo_map_if} ${mlo_repl_map_if} "${repl_map_config}" "${hapd_mlo_config}" "${supplicant_mlo_config}"
			mlo_map_if=${mlo_repl_map_if}
		fi
	fi

	# tear down MLO before powering down a MLO interface
	sh ${DEBUG_SCR} /tmp/wifi_dsps_mlo.override pre_powerdown ${ifname} ${mlo_map_if} ${wlif_list}
}

# mlo_post_powerdown_override <ifname> - after <ifname> is powered down, finishes
# an in-progress MAP role migration by bringing the new default MAP back up.
function mlo_post_powerdown_override()
{
	local ifname=$1

	if [[ ! -e "/proc/mlo_ipc/mlo_config" ]]; then
		return
	fi

	# post power-down operations for MAP migration
	if [[ $no_pcie_unbind -eq 0 ]]; then
		need_mlo_reconfig=$(mlo_powerdown_reconfig_check ${ifname})
		echo "need_mlo_reconfig ${need_mlo_reconfig}"
		if [[ "${need_mlo_reconfig}" == "update" ]]; then
			sh ${DEBUG_SCR} /tmp/wifi_dsps_mlo.override post_powerdown_dflt_map ${mlo_repl_map_if} "${repl_map_config}" "${hapd_mlo_config}" "${supplicant_mlo_config}"
		fi
	fi
}

# mlo_pre_powerup_override <ifname> - before powering up <ifname>, applies the
# right MLO config depending on whether <ifname> is the default MAP, the
# replacement MAP, or another AAP link.
function mlo_pre_powerup_override()
{
	local ifname=$1

	if [[ ! -e "/proc/mlo_ipc/mlo_config" ]]; then
		return
	fi

	# pre power-up operations for MAP migration

	if [[ $no_mlo_reconfig -eq 1 ]]; then
		echo "skip MLO role migration"
		return
	fi

	# powering up dflt MAP (MAP)
	if [[ ${ifname} == ${mlo_dflt_map_if} ]]; then
		# set dflt MAP config before power up dflt MAP
		if [[ ${ifname} != ${mlo_map_if} ]]; then
			sh ${DEBUG_SCR} /tmp/wifi_dsps_mlo.override pre_powerup ${mlo_map_if} "${dflt_map_config}" "${hapd_mlo_config}" "${supplicant_mlo_config}"
			return
		fi
	# powering up repl MAP (AAP1)
	elif [[ ${ifname} == ${mlo_repl_map_if} ]]; then
		# set repl MAP config if current(dflt) MAP is in power-down and any AAP is up
		if [[ ${ifname} != ${mlo_map_if} ]] &&
			[[ -e "/tmp/wifi_dsps_${mlo_map_if}.powerup" ]]; then
			any_aap_up=$(any_other_mlo_aap_is_up ${ifname})
			echo "any_aap_up ${any_aap_up}"
			if [[ "${any_aap_up}" == "yes" ]]; then
				sh ${DEBUG_SCR} /tmp/wifi_dsps_mlo.override pre_powerup ${mlo_map_if} "${repl_map_config}" "${hapd_mlo_config}" "${supplicant_mlo_config}"
				return
			fi
		fi
	# powering up the other AAP (AAP2)
	else
		# set repl MAP config if current(dflt) MAP is in power-down but repl MAP is up
		if [[ ${mlo_repl_map_if} != ${mlo_map_if} ]] &&
			[[ -e "/tmp/wifi_dsps_${mlo_map_if}.powerup" ]]; then
			sh ${DEBUG_SCR} /tmp/wifi_dsps_mlo.override pre_powerup ${mlo_map_if} "${repl_map_config}" "${hapd_mlo_config}" "${supplicant_mlo_config}"
			return
		fi
	fi
}

# mlo_post_powerup_override <ifname> - after <ifname> is powered up, brings the
# MLO link back up if this MAP was down and another AAP is currently up.
function mlo_post_powerup_override()
{
	local ifname=$1

	if [[ -e "/proc/mlo_ipc/mlo_config" ]]; then
		update_mlo_unit
	fi

	# return if MAP is not powered up
	if [[ -e "/tmp/wifi_dsps_${mlo_map_if}.powerup" ]]; then
		return
	fi

	any_aap_up=$(any_other_mlo_aap_is_up ${mlo_map_if})
	if [[ $debug -eq 1 ]] ; then
		echo "any_aap_up ${any_aap_up}"
	fi
	if [[ "${any_aap_up}" == "yes" ]]; then
		sh ${DEBUG_SCR} /tmp/wifi_dsps_mlo.override post_powerup ${ifname}
	fi
}

SYS_NET=/sys/class/net
SYS_PCI=/sys/bus/pci
SYS_PCI_DEV=${SYS_PCI}/devices
SYS_PCI_DRV=${SYS_PCI}/drivers
SYS_PLT=/sys/bus/platform
SYS_PLT_DRV=${SYS_PLT}/drivers
PROC_PCI_REG=/proc/pcie_hcd/regulators

# Generate regulator instance list for multi-function devices
function get_pcie_regulator_list()
{
	endpoint_fn=$1
	reg_count=$2
	regulator_list="";

	if [ ${reg_count} -gt 1 ]; then
		for idx in $(seq 0 $((reg_count/2 - 1))); do
			instance=$((reg_count%2 + endpoint_fn * (reg_count/2) + idx));
			if [ -z "${regulator_list}" ]; then
				regulator_list="${instance}";
			else
				regulator_list="${regulator_list} ${instance}";
			fi;
		done;
	fi;

	echo ${regulator_list};
}

#
# gen_pcie_bind_script - Generate PCIe device bind/unbind script for
#                        WiFi interface power management
#
# Summary:
#   This function generates shell script code to dynamically bind or
#   unbind WiFi PCIe endpoint devices and their associated root-complex
#   controllers. It handles multi-function PCIe devices with per-function
#   voltage regulators and manages the proper sequencing of driver
#   binding/unbinding operations.
#
# Parameters:
#   $1 (ifname)  - WiFi network interface name (e.g., wl0, wl1)
#   $2 (is_bind) - Operation mode: non-zero for bind (power up),
#                  zero for unbind (power down)
#
function gen_pcie_bind_script()
{
	local ifname=$1;
	local is_bind=$2;
	local endpoint_dev endpoint_drv endpoint_addr endpoint_fn;
	local endpoint_count;
	local rootcplx_dev rootcplx_drv rootcplx_addr rootcplx_node;
	local pcie_domain reg_count nvram_reg_count;

	# Gather PCIe endpoint device information for the WiFi interface.
	# Device address format: DDDD:BB:DD.F where:
	#   DDDD = Domain, BB = Bus, DD = Device, F = Function
	endpoint_dev=$(basename $(
		ls -l ${SYS_NET}/${ifname}/device 2>/dev/null | \
			awk '{print $NF}'
	));
	# Get the driver name bound to this endpoint
	endpoint_drv=$(basename $(
		ls -l ${SYS_PCI_DEV}/${endpoint_dev}/driver 2>/dev/null | \
			awk '{print $NF}'
	));
	# Extract function number from device address (e.g., .0, .1)
	endpoint_fn=$(echo "$endpoint_dev" | cut -d. -f2);
	echo "endpoint_fn=${endpoint_fn};"
	# Extract base address without function (DDDD:BB:DD)
	endpoint_addr=$(echo "$endpoint_dev" | cut -d. -f1);
	# Count total endpoints with same base address (multi-function)
	endpoint_count=$(
		ls ${SYS_PCI_DEV} | grep ${endpoint_addr} 2>/dev/null | \
			awk 'END {print NR}'
	);

	# Extract PCIe domain and determine root-complex device.
	# Root-complex device is typically at bus 00, device 00, function 0
	# (assuming no PCIe bridge support).
	pcie_domain=$(echo "$endpoint_dev" | cut -d: -f1);
	rootcplx_dev="${pcie_domain}:00:00.0";

	# Handle internal WiFi without standard root-complex topology
	if [ ! -e ${SYS_PCI_DEV}/${rootcplx_dev} ]; then
		rootcplx_dev=${endpoint_dev};
	fi

	# Get the device tree node name for root-complex
	rootcplx_node=$(
		ls -l ${SYS_PCI_DEV}/${rootcplx_dev} 2>/dev/null | \
			awk '{print $NF}' | awk -F'/' '{print $(NF-2)}'
	);
	# Locate root-complex driver name from platform bus
	rootcplx_drv=$(
		ls -Ld ${SYS_PLT_DRV}/*/${rootcplx_node} 2>/dev/null | \
			awk -F'/' '{print $(NF-1)}'
	);

	# Determine per-function voltage regulator availability.
	# Multi-function devices may have independent regulators per function.
	# Regulator naming: <rc_addr>:<domain>:<ep_fn>:<regulator_name>
	if [ -d ${PROC_PCI_REG} ] && [ ${endpoint_count} -gt 1 ]; then
		rootcplx_addr=$(echo "$rootcplx_node" | cut -d. -f1);
		# Count available regulators for this domain
		reg_count=$(
			ls ${PROC_PCI_REG}/${rootcplx_addr}:${pcie_domain}:* \
				2>/dev/null | awk 'END {print NR}'
		);
		# SDK is using 4GPIO configuration. If the device is a 2GPIO daughter board,
		# reduce the regulator count by 2.
		if [ ${reg_count} -gt 3 ] && [ -e "/tmp/wifi_dsps_${ifname}.db_2gpio" ]; then
			reg_count=$((reg_count - 2));
		fi
	else
		reg_count=0;
	fi

	# Priority 2: NVRAM configuration (wlX_dsps_reg_count)
	nvram_reg_count=$(nvram get ${ifname}_dsps_reg_count 2>/dev/null)
	if [ -n "${nvram_reg_count}" ] && \
		[ "${nvram_reg_count}" -ge 0 ] 2>/dev/null && \
		[ "${nvram_reg_count}" -le "${reg_count}" ] 2>/dev/null; then
		reg_count=${nvram_reg_count}
	fi

	# Priority 1: Command line override (--reg_count=x)
	if [ ${reg_count_override} -ge 0 ]; then
		reg_count=${reg_count_override};
	fi
	echo "reg_count=${reg_count};"

	reglist="";
	reglist=$(get_pcie_regulator_list ${endpoint_fn} ${reg_count});
	echo "reglist=\"${reglist}\";"

	alt_ep_fn="";
	alt_ep_reglist="";
	if [ ${endpoint_count} -eq 2 ]; then
		alt_ep_fn=$((1 - endpoint_fn));
		alt_ep_reglist=$(get_pcie_regulator_list ${alt_ep_fn} ${reg_count});
	fi
	echo "alt_ep_fn=${alt_ep_fn};"
	echo "alt_ep_reglist=\"${alt_ep_reglist}\";"

	# Generate runtime bind or unbind script for execution
	if [ ${is_bind} -ne 0 ]; then
		# ===== Generate PCIe BIND script (power up) =====
		echo "
			SYS_NET=${SYS_NET};
			active_ep_count=\$(
				ls -l \${SYS_NET}/wl[0-3]/device 2>/dev/null | \
					grep ${pcie_domain} | awk 'END {print NR}'
			);
			if [ \${active_ep_count} -eq 0 ]; then
				echo ${rootcplx_node} > \
					${SYS_PLT_DRV}/${rootcplx_drv}/bind;
				alt_ifname=\$(
					ls -ld \${SYS_NET}/wl[0-3]/device 2>/dev/null | \
						grep ${pcie_domain} | grep -v ${ifname} | \
						awk -F'/' '{print \$5}'
				);
				if [ ! -z \${alt_ifname} ]; then
					alt_ep_dev=\$(
						basename \`ls -l \
							${SYS_NET}/\${alt_ifname}/device | \
							awk '{print \$NF}'\`
					);
					alt_ep_drv=\$(
						basename \`ls -l \
							${SYS_PCI_DEV}/\${alt_ep_dev}/driver | \
							awk '{print \$NF}'\`
					);
					echo \${alt_ep_dev} > \
						${SYS_PCI_DRV}/\${alt_ep_drv}/unbind;
				fi;
				for instance in ${alt_ep_reglist}; do
					wl -i ${ifname} si_power_down ${alt_ep_fn};
					alt_reg=\$(
						ls ${PROC_PCI_REG}/${rootcplx_addr}:${pcie_domain}:\${instance}:*
					);
					echo 0 > \${alt_reg};
				done;
			else
				for instance in ${reglist}; do
					reg=\$(
						ls ${PROC_PCI_REG}/${rootcplx_addr}:${pcie_domain}:\${instance}:*
					);
					echo 1 > \${reg};
				done;
				if [ ${reg_count} -gt 1 ]; then
					active_ep_ifname=\$(
						ls -l \${SYS_NET}/wl[0-3]/device 2>/dev/null | \
							grep ${pcie_domain} | cut -d/ -f5
					);
					if [ ! -z \${active_ep_ifname} ]; then
						wl -i \${active_ep_ifname} si_power_up \${endpoint_fn};
					fi;
				fi;
				echo ${endpoint_dev} > \
					${SYS_PCI_DRV}/${endpoint_drv}/bind;
			fi;
		"
	else
		# ===== Generate PCIe UNBIND script (power down) =====
		echo "
			set -x;
			SYS_NET=${SYS_NET};
			echo ${endpoint_dev} > \
				${SYS_PCI_DRV}/${endpoint_drv}/unbind;
			active_ep_count=\$(
				ls -l \${SYS_NET}/wl[0-3]/device 2>/dev/null | \
					grep ${pcie_domain} | awk 'END {print NR}'
			);
			if [ \${active_ep_count} -eq 0 ]; then
				echo ${rootcplx_node} > \
					${SYS_PLT_DRV}/${rootcplx_drv}/unbind;
			elif [ ${reg_count} -gt 1 ]; then
				active_ep_ifname=\$(
					ls -l \${SYS_NET}/wl[0-3]/device 2>/dev/null | \
						grep ${pcie_domain} | cut -d/ -f5
				);
				if [ ! -z \${active_ep_ifname} ]; then
					wl -i \${active_ep_ifname} si_power_down \${endpoint_fn};
				fi;
				for instance in ${reglist}; do
					reg=\$(
						ls ${PROC_PCI_REG}/${rootcplx_addr}:${pcie_domain}:\${instance}:*
					);
					echo 0 > \${reg};
				done;
			fi;
		"
	fi
}

function gen_powerup_script()
{
	local ifname=$1
	shift;
	wlif_list=$@
	# "apsta 1" means this radio is running in AP-STA (repeater uplink) mode
	apsta=`wl -i ${ifname} apsta | grep 1`
	hapd_ifrs=${wlif_list}
	first_hapd_ifr=${ifname}

	if [[ ! -z ${apsta} ]]; then
		hapd_ifrs=$(echo "$wlif_list" | cut -d' ' -f2-)
		first_hapd_ifr=$(echo "$wlif_list" | cut -d' ' -f2)
	fi

	pid_hostapd=$(get_hostapd_pid ${ifname})
	if [[ ! -z ${pid_hostapd} ]]; then
		cmd_hostapd=`cat /proc/${pid_hostapd}/cmdline  | awk '{printf $1 " " }';`
	fi
	devaddr_node=$(get_pcie_devaddr $ifname)
	gen_gpio_powerup_override $ifname
	gen_wifirf_powerup_override $ifname

	if [[ $no_pcie_unbind -eq 0 ]]; then
		gen_pcie_bind_script $ifname 1
		if [[ "$model" == BCARouter ]]; then
			echo "wlaffinity apply powerup;"
		fi
	fi
	cat <<-WLCONF_UP_EOF
		wlconf ${ifname} up;
		if [[ \$? -ne 0 ]]; then
			sleep 1;
			echo "retry wlconf up";
			wlconf ${ifname} up;
		fi;
		echo "wlconf up(\$?) finished";
	WLCONF_UP_EOF
	# bring up interface manually in some cases, e.g dfs fixed channel case
	cat <<-IFCONFIG_UP_EOF
		[[ -z \$(brctl show|grep ${ifname}) ]] && sleep 1;
		for wlif in ${wlif_list}; do ifconfig \${wlif} up; sleep 1; done;
	IFCONFIG_UP_EOF

	# for CMWIFI platforms, add wl/flowmgr/netxl binding if available for interface
	[[  ${model} =~ "CMWIFI" ]] && echo "_wifi_setup.sh add_ifaces_to_flowmgr -i ${ifname};"
	[[  ${model} =~ "CMWIFI" ]] && echo "_wifi_setup.sh add_wl_netxl -i ${ifname};"

	pid_eapd=`pidof eapd`
	if [[ ! -z ${pid_eapd} ]] ; then
		echo "for tmp in \`pidof eapd\`; do kill -s 12 \${tmp}; done;"
	fi

	if [[ ! -z "${cmd_hostapd}" ]]; then
		cat <<-HAPD_ENABLE_EOF
			echo "hapd enable started";
			for ifr in ${hapd_ifrs}; do hostapd_cli -i \${ifr} enable; done;
			echo "hapd enable finished";
		HAPD_ENABLE_EOF
		chanspec=`nvram get ${ifname}_chanspec`
		if [[ "$chanspec" != "0" ]]; then
			cat <<-HAPD_POLL_EOF
				echo "polling hapd status started";
				while true;
				do
					hapd_intf_state=\`hostapd_cli -i ${first_hapd_ifr} status | grep state | cut -d '=' -f 2\`;
					if [[ "\${hapd_intf_state}" == "ENABLED" ]] ||
						[[ "\${hapd_intf_state}" == "DFS" ]] ||
						[[ "\${hapd_intf_state}" == "" ]]; then
						break;
					fi;
					if [[ "\${hapd_intf_state}" == "DISABLED" ]]; then
						echo "ERROR: hostapd is in DISABLED state - enable failed";
						rm -f /tmp/.wifi_dsps_lock;
						exit 0;
					fi;
					sleep 1;
				done;
				echo "polling hapd status finished";
			HAPD_POLL_EOF
		fi
	fi

	if [[ -z ${apsta} ]]; then
		pid_acsd2=`pidof acsd2`
	fi

	if [[ ! -z ${pid_acsd2} ]] ; then
		acs_cli_mode=`acs_cli2 -i ${ifname} mode|sed s/\:.*//`;
		echo "
			echo \"acs restart started\";
			acs_cli2 -i ${ifname} mode ${acs_cli_mode};
			acs_cli2 -i ${ifname} acs_restart;
			echo \"acs restart finished\";
		"
	fi
	pid_escand=`pidof escand`
	if [[ ! -z ${pid_escand} ]] ; then
		es_cli_mode=`es -i ${ifname} mode|sed s/\:.*//`;
		echo "es -i ${ifname} mode ${es_cli_mode}";
	fi
}

function gen_powerdown_script()
{
	local ifname=$1
	shift;
	wlif_list=$@
	pid_hostapd=$(get_hostapd_pid ${ifname})
	pid_acsd2=`pidof acsd2`
	pid_escand=`pidof escand`
	devaddr_node=$(get_pcie_devaddr $ifname)
	is_hwa_cap=`wl -i ${ifname} cap | grep hwa`
	# "apsta 1" means this radio is running in AP-STA (repeater uplink) mode
	apsta=`wl -i ${ifname} apsta | grep 1`
	hapd_ifrs=${wlif_list}

	if [[ ! -z ${apsta} ]]; then
		hapd_ifrs=$(echo "$wlif_list" | cut -d' ' -f2-)
	fi

	[[ ! -z ${pid_acsd2} ]] && echo "acs_cli2 -i ${ifname} mode 0;"
	[[ ! -z ${pid_escand} ]] && echo "es -i ${ifname} mode 0;"
	[[ $no_pcie_unbind -eq 0 ]] &&  [[ ! -z "${is_hwa_cap}" ]] && echo "wl -i ${ifname} hwa_rxpost_reclaim_en 1;"

	# for CMWIFI platforms, remove wl/netxl binding if exists interface
	[[  ${model} =~ "CMWIFI" ]] && echo "_wifi_setup.sh rm_wl_netxl -i ${ifname};"

	echo "
		wlconf ${ifname} down;
		for wlif in ${wlif_list}; do ifconfig \${wlif} down; done;
	"
	if [[ ! -z ${pid_hostapd} ]]; then
		if [[ -e ${DM_DIR}/${pid_hostapd} ]]; then
			rm -f ${DM_DIR}/${pid_hostapd}
		fi
		echo "for ifr in ${hapd_ifrs}; do hostapd_cli -i \${ifr} disable; done;"
	fi
	if [[ $no_pcie_unbind -eq 0 ]]; then
		echo "
			wlaffinity save powerdown;
		"
		gen_pcie_bind_script $ifname 0
	fi
	gen_gpio_powerdown_override $ifname
	gen_wifirf_powerdown_override $ifname
}

# Re-derive no_pcie_unbind from how the interface was last powered down,
# in case the current invocation's --no-pcie-unbind state disagrees with it.
function detect_pcie_unbind_override()
{
	pcie_unbind=`grep unbind /tmp/wifi_dsps_${ifname}.powerdown`
	if [[ "$pcie_unbind" != "" ]] && [[ $no_pcie_unbind -eq 1 ]]; then
		no_pcie_unbind=0
		echo "override no_pcie_unbind $no_pcie_unbind"
	elif [[ "$pcie_unbind" == "" ]] && [[ $no_pcie_unbind -eq 0 ]]; then
		no_pcie_unbind=1
		echo "override no_pcie_unbind $no_pcie_unbind"
	fi
}

#load, initialize script variables
__init;

#Start operation
acquire_lock;
	is_mlo_if=$(get_mlo_ap_config $ifname)
	if [[ ! "${is_mlo_if}" -eq "-1" ]] &&
	     [[ ! -e "/tmp/wifi_dsps_mlo.override" ]]; then
		mlo_override=$(gen_mlo_override_script)
		echo ${mlo_override} >> /tmp/wifi_dsps_mlo.override;
	fi

	if [[ $operation == "power_down" ]]; then
		if [ -e "/tmp/wifi_dsps_${ifname}.powerdown" ]; then
			echo "Radio $ifname already in power down state"
			release_lock;
			exit 0;
		fi
	elif [[ $operation == "power_up" ]]; then
		if [ ! -f "/tmp/wifi_dsps_${ifname}.powerup" ]; then
			echo "Radio $ifname already in power up state"
			release_lock;
			exit 0;
		else
			detect_pcie_unbind_override
		fi
	elif [[ $operation == "mlo_radio_off" ]]; then
		if [ -e "/tmp/wifi_dsps_${ifname}.powerdown" ]; then
			echo "Radio $ifname already in power down state"
			release_lock;
			exit 0;
		elif [[ "${is_mlo_if}" -eq "-1" ]]; then
			echo "Radio $ifname is not a MLO interface"
			release_lock;
			exit 0;
		else
			no_pcie_unbind=1
			echo "no_pcie_unbind $no_pcie_unbind"
		fi
	elif [[ $operation == "mlo_radio_on" ]]; then
		if [ ! -f "/tmp/wifi_dsps_${ifname}.powerup" ]; then
			echo "Radio $ifname already in power up state"
			release_lock;
			exit 0;
		elif [[ "${is_mlo_if}" -eq "-1" ]]; then
			echo "Radio $ifname is not a MLO interface"
			release_lock;
			exit 0;
		else
			detect_pcie_unbind_override
		fi
	fi

	if [[ $operation == "power_down" ]] || [[ $operation == "mlo_radio_off" ]]; then
		# check if device is registered with pcie subsystem */
		devaddr=`ls -Ld ${PCIE_DEV_PATH}/${ifname} 2> /dev/null | cut -d '/' -f ${PCIE_NODE_DEPTH} | cut -d '.' -f 1`
		vdevaddr=`ls -Ld ${VPCIE_DEV_PATH}/${ifname} 2> /dev/null | cut -d '/' -f ${PCIE_NODE_DEPTH} | cut -d '.' -f 1`
		bss_list=`ifconfig -a  | grep wl | awk '{print $1}' | grep ${ifname}`
		if [[ -z $devaddr ]] && [[ -z $vdevaddr ]]; then
			echo "Radio $ifname not initialized"
			release_lock;
			exit 0;
		fi

		[[ ! ${is_mlo_if} -eq "-1" ]] && (mlo_pre_powerdown_override ${ifname} ${bss_list});

		powerup_cmd_seq=$(gen_powerup_script ${ifname} ${bss_list})
		powerdown_cmd_seq=$(gen_powerdown_script ${ifname} ${bss_list})
		#gen script : device is transitioning to powerdown
		echo ${powerdown_cmd_seq} >> /tmp/wifi_dsps_${ifname}.powerdown

		#execute script: transition to power down state
		sh ${DEBUG_SCR} /tmp/wifi_dsps_${ifname}.powerdown
		#gen script: device in power down
		echo ${powerup_cmd_seq} >> /tmp/wifi_dsps_${ifname}.powerup

		[[ ! ${is_mlo_if} -eq "-1" ]] && (mlo_post_powerdown_override ${ifname});
	fi

	if [[ $operation == "power_up" ]] || [[ $operation == "mlo_radio_on" ]]; then
		[[ ! ${is_mlo_if} -eq "-1" ]] && (mlo_pre_powerup_override ${ifname});
		#rm script : device is transitioning to power up
		rm /tmp/wifi_dsps_${ifname}.powerdown
		#execute script: transition to power up state
		sh ${DEBUG_SCR} /tmp/wifi_dsps_${ifname}.powerup
		# wait for network interface to be registered
		while [[ -z `ls -d /sys/class/net/${ifname} 2> /dev/null` ]]
		do
			echo "wifi_dsps.sh: interface ${ifname} not added to network stack, sleep(1)"
			sleep 1
		done
		#rm script: device powered up/configured state
		rm /tmp/wifi_dsps_${ifname}.powerup

		[[ ! ${is_mlo_if} -eq "-1" ]] && (mlo_post_powerup_override ${ifname});

	fi

#Operation completed
release_lock;
exit
