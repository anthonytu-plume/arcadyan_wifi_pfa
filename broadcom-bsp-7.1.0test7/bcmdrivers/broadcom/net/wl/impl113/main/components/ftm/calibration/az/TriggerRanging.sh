#!/bin/bash
###################################################################
# Script Name   : sh TriggerRanging.sh <init_ip> <resp_ip> <actual_distance_between_devices_in_m> <bwConfig> <frameConfig> <log_folder> <result_file> <no_loop> <avb> <he> <typ:mc/ntb>
#
# Copyright 2026 Broadcom
#
# This program is the proprietary software of Broadcom and/or
# its licensors, and may only be used, duplicated, modified or distributed
# pursuant to the terms and conditions of a separate, written license
# agreement executed between you and Broadcom (an "Authorized License").
# Except as set forth in an Authorized License, Broadcom grants no license
# (express or implied), right to use, or waiver of any kind with respect to
# the Software, and Broadcom expressly reserves all rights in and to the
# Software and all intellectual property rights therein.  IF YOU HAVE NO
# AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
# WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
# THE SOFTWARE.
#
# Except as expressly set forth in the Authorized License,
#
# 1. This program, including its structure, sequence and organization,
# constitutes the valuable trade secrets of Broadcom, and you shall use
# all reasonable efforts to protect the confidentiality thereof, and to
# use this information only in connection with your use of Broadcom
# integrated circuit products.
#
# 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
# "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
# REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
# OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
# DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
# NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
# ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
# CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
# OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
#
# 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
# BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
# SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
# IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
# IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
# ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
# OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
# NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
#
#
# <<Broadcom-WL-IPTag/Proprietary:>>
#
# $Id: TriggerRanging.sh 879318 2026-09-18 20:17:53Z $
###################################################################
if [ $# -ne 11 ]; then
	echo
	echo "Usage  : ./TriggerRanging.sh <init_id> <resp_id> <Act.Dist. b/w devices in m> <bwConfig> <frameConfig> <log/file> <result.txt> <no_loop> <avb> <he> <typ>"
	echo "Example: ./TriggerRanging.sh 192.168.1.5 192.168.1.1 2 80 VHT logs/VHT80 res_delay_value.txt 100 0 0 az"
	echo "* Make sure that all the proxd settings in NVRAM are made zeros *"
	echo
	exit
fi
i_id=$1 	# Initiator ID
r_id=$2 	# Responder ID
actual_dist=$3 	# Actual distance between the devices in meters
bwConfig=$4 	# Present BW configuration
frameConfig=$5 	# Present frame configuration
log_folder=$6 	# All the logs are present in this folder
delay_value_file=$7 	# Total delay values for present frame and bw is available in this file
no_loop=$8
avb=$9		# 1-> Force AVB timestamping; 0-> Use PHYTS mode on supported bws (fallback to avb upon failure)
# RTT time units
timeunits='ps' # ps, ns
# debug variables
verbose=0
debug=0
debug_init=1
debug_resp=1
#43694 has 5g=wl0, 2g=wl1
#47622 has 5g=wl1, 2g=wl0
#47623 has 5g=wl0, 2g=wl1
#43974 has 5g=wl1, 2g=wl2
#47722 has 5g=wl2, 2g=wl1
#49428 has 5g=wl0, 2g=wl2
g_5g_intf="wl1"
g_2g_intf="wl0"
responder_mac_5g="00:12:34:56:55:aa"
responder_mac_2g="00:12:34:56:22:bb"
initiator_mac="00:99:99:99:99:cc"
g_cms=1
g_icore=255 # initiator tx core: 255 means rotate tx cores on latest code that supports it; if not supported 255 means core 0
g_rcore=255 # responder tx core: 255 means rotate tx cores on latest code that supports it; if not supported 255 means core 0
g_he=${10}  # input from kCalib.sh -- whether to use HE instead of VHT for phyts
typ=${11}
# 0 is for calibration and 65535 is auto.
g_kval=0

#-------------------------------------------------------------------------------------------------#
# Function definitions
#-------------------------------------------------------------------------------------------------#
adb () {
	#EAP: do telnet instead of adb
	HOST=$2
	USER='admin'
	PASSWD='admin'
	CMD='sh'

	#echo "EXECUTING(): \"$@\""
	#grep out some of the telnet connection messages
	if [ $g_cms -eq 1 ]; then
		{ echo $USER; sleep 0.1; echo $PASSWD; sleep 0.1; echo $CMD; echo "${@:4}"; sleep 0.1; } | telnet $2 | grep -v -e Busy -e Enter -e Trying -e Escape -e Connected -e Pass -e User -e Broadband -e Connection
	else
		# no user/passwd
		{ echo "${@:4}"; sleep 0.1; } | telnet $2 | grep -v -e Busy -e Enter -e Trying -e Escape -e Connected
	fi
}

#-------------------------------------------------------------------------------------------------#
# Main flow
#-------------------------------------------------------------------------------------------------#
main () {
	createLogFolder $log_folder
	enableLogs $r_id $debug_resp
	enableLogs $i_id $debug_init

	setParameters $bwConfig $frameConfig $typ

	printv "Run Calibration across each supported radio channel"
	for ((index=0;index<${#radio_chanspec[@]};index++))
	do
		radio_chan=${radio_chanspec[$index]}
		burst_chan=${burst_chanspec[$index]}

		assoc=0

		resetDevice $r_id $assoc
		resetDevice $i_id $assoc

		if [ "$bwConfig" = "2G20" -o "$bwConfig" == "2G40" ]; then
			peer_mac=$responder_mac_2g
		else
			peer_mac=$responder_mac_5g
		fi
		setCountry $r_id $i_id

		fileConfig $burst_chan

		# Setup soft AP -> Responder
		printv "Configuring AP responder"
		setupSoftAP $r_id $radio_chan $frameConfig $bwConfig $typ

		# EAP: change interface names
		intf_2g=$g_2g_intf
		intf_5g=$g_5g_intf
		if [ "$bwConfig" = "2G20" -o "$bwConfig" = "2G40" ]; then
			intf=$intf_2g
		else
			intf=$intf_5g
		fi

		adb -s $i_id shell wl -i $intf down
		adb -s $i_id shell wl -i $intf ftm enable
		if [ "$bwConfig" == "2G20" -o "$bwConfig" == "2G40" ]; then
			adb -s $i_id shell wl -i $intf band b
			#adb -s $i_id shell wl -i $intf country JP
			adb -s $i_id shell wl -i $intf country ALL
			adb -s $i_id shell wl -i $intf vht_features 3
		else
			adb -s $i_id shell wl -i $intf band a
			adb -s $i_id shell wl -i $intf country ALL
#			adb -s $i_id shell wl -i $intf country US

			adb -s $i_id shell wl -i $intf dfs_preism 0

			if [ "$bwConfig" == "160" ]; then
				adb -s $i_id shell wl -i $intf bw_cap 5g 15
			else
				adb -s $i_id shell wl -i $intf bw_cap 5g 7
			fi
		fi
		adb -s $i_id shell wl -i $intf chanspec $burst_chan
		adb -s $i_id shell wl -i $intf cur_etheraddr $initiator_mac
		adb -s $i_id shell wl -i $intf up
		adb -s $i_id shell wl -i $intf ssid "testftmOTAinitiator"

		echo
		echo "FrameType: $frameConfig, BW: $bwConfig"
		echo "Radio-Channel: $radio_chan, Burst-Channel: $burst_chan"
		echo "Sub-Band: $subband, No.MeasurementFrames: $no_meas_frames"
		echo "FTM Type: $typ"
		echo

		if [ $debug -eq 1 ]; then
			clearDmesg $r_id
			clearDmesg $i_id
		fi

		if [[ $typ == "ntb" ]]; then
			#adb -s $i_id shell wl -i $intf ftm config debug-mask 0xfffff7ff
			adb -s $i_id shell wl -i $intf ftm $typ config req-retries 0
			adb -s $i_id shell wl -i $intf ftm $typ config retries 0
			adb -s $i_id shell wl -i $intf ftm $typ config ftm-sep 50ms
		fi

		adb -s $i_id shell wl -i $intf ftm tune 2 -k $g_kval

		# Perform Ranging -> Initiator
		if [[ $typ == "mc" ]]; then
			adb -s $i_id shell wl -i $intf ftm tune 2 -c $g_icore

			if [ "$frameConfig" = "LEG6" -o "$frameConfig" = "LEGNON6" ]; then
				adb -s $i_id shell wl -i $intf ftm tune 2 -b 0
			else
				adb -s $i_id shell wl -i $intf ftm tune 2 -b 1
			fi

			adb -s $i_id shell wl -i $intf ftm $typ config burst-duration 128
			adb -s $i_id shell wl -i $intf ftm $typ config burst-timeout 128
		fi

		adb -s $i_id shell wl -i $intf ftm $typ config num-ftm $no_meas_frames
		echo "burst_chan : $burst_chan"
		adb -s $i_id shell wl -i $intf ftm $typ config chanspec $burst_chan
		adb -s $i_id shell wl -i $intf ftm $typ config peer $peer_mac

		if [[ $typ == "mc" ]]; then
			if [ $avb -eq 1 ]; then
				adb -s $i_id shell wl -i $intf ftm $typ config options +avb-ts
			else
				adb -s $i_id shell wl -i $intf ftm $typ config options -avb-ts
			fi
		elif [[ $typ == "ntb" ]]; then
			echo "Type: $typ"
			#adb -s $i_id shell wl -i $intf phymsglevel +tmp
			#adb -s $r_id shell wl -i $intf phymsglevel +tmp
			#adb -s $i_id shell wl -i $intf txpwr1 -o -d 5
			#adb -s $r_id shell wl -i $intf txpwr1 -o -d 5
		fi
		printv "Trigger Ranging"
		i=0
		while [ $i -lt $no_loop ]
		do
			triggerRanging $i_id $burst_chan $frameConfig $no_meas_frames "$folder_name/$iovar_file" $intf $assoc $typ
		    i=`expr $i + 1	`
                        echo ""
                        echo ""
                        echo "**** Loop Count : ${i} ****"
                        echo ""
                        echo ""
			printf "."
		done
		echo ""

		if [ $debug -eq 1 ]; then
			cat "$folder_name/$iovar_file"
			chan_name=${burst_chan/\//_}
			readDmesg $r_id $folder_name $chan_name
			readDmesg $i_id $folder_name $chan_name
			printv "Collected logs"
		fi

		printv "Compute Total delay"
		computeTotalDelay $folder_name $iovar_file $radio_chan $burst_chan $bwConfig $typ
		sleep 0.1

		# Remove soft AP -> Responder
		#printv "Deleting SoftAP Interface"
		#cleanupSoftAP $r_id
		# Remove STA interface -> Initiator
		#printv "Deleting STA interface, if other than wlan0"
		#cleanupStaInterface $i_id $intf

	done
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Print if verbose is set
printv () {
	if [ $verbose -eq 1 ]; then
		echo $@
	fi
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Read VHT Base channels, arg: {BW}
# Base channels are available once all the VHT default modes are executed
readBaseChannels () {
	BW=$1

	index=0
	while read line ; do
	    base_channel[$index]="$line"
	    index=$(($index+1))
	done < logs/base_channels.txt

	case $BW in
		"160")
			chidx=0
			;;
		"80")
			chidx=1
			;;
		"40")
			chidx=2
			;;
		"20")
			chidx=3
			;;
		"2G20")
			chidx=4
			;;
	esac

	echo ${base_channel[$chidx]}
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# subband mode, arg: {BW}
# Find radio and burst BW for sub-band case
subbandMode () {
	BW=$1

	radioBW=`echo $BW | cut -d"N" -f2`
	burstBW=`echo $BW | cut -d"I" -f1`
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# get channel no, arg: {chanspec}
getChanNo () {
	chanspec=$1
	echo "$chanspec" | cut -d"/" -f1
}
# get chanel bw, arg: {chanspec}
getchanBW () {
	chanspec=$1
	echo $chanspec | cut -d"/" -f2
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# set test parameters, arg: {BW FrameType}
setParameters () {
	bw=$1
	frame=$2
	typ=$3

	# Set channels to runs
	if [ $bw == "160" -o $bw == "80" -o $bw == "40" -o $bw == "20" -o $bw == "2G20" -o $bw == "2G40" ]; then
		if [ $frame == "VHT" ] || [ $frame == "HE"  ]; then
			# Run all supported channels for VHT frames (default nvram setting)
			# Taking only one primary channel no, as the delay value should be
			# independent of primary channel no
			if [[ $typ == "ntb" ]]; then
				case $bw in
					"160")
						radio_chanspec=( "36/160" "100/160" "149/160" )
						;;
					"80")
						radio_chanspec=( "36/80" "52/80"  "100/80" "116/80" "132/80" "149/80" "165/80" )
						;;
					"40")
						radio_chanspec=( "36/40" "44/40" "52/40" "60/40" "100/40" "108/40" "116/40" "124/40" "132/40"
                                                "140/40" "149/40" "157/40" "165/40" "173/40" )
						;;
					"20")
						radio_chanspec=( "36/20" "40/20" "44/20" "48/20" "52/20" "56/20" "60/20" "64/20"
						"100/20" "104/20" "108/20" "112/20" "116/20" "120/20" "124/20" "128/20" "132/20" "136/20" "140/20" "144/20"
						"149/20" "153/20" "157/20" "161/20" "165/20" "169/20" "173/20" "177/20" )
						;;
					"2G20")
						radio_chanspec=( "1" "2" "3" "4" "5" "6" "7" "8" "9" "10" "11" "12" "13" "14" )
						;;
					"2G40")
						radio_chanspec=( "1l" "2l" "3l" "4l" "5l" "6l" "11u" "12u" "13u" )
						;;
				esac
			else
				case $bw in
					"160")
						radio_chanspec=( "36/160" "100/160" )
						;;
					"80")
						radio_chanspec=( "36/80" "52/80" "100/80" "116/80" "132/80" "149/80" )
						;;
					"40")
						radio_chanspec=( "36/40" "44/40" "52/40" "60/40" "100/40" "108/40"
							"116/40" "124/40" "132/40" "140/40" "149/40" "157/40" )
						;;
					"20")
						radio_chanspec=( "36/20" "40/20" "44/20" "48/20" "52/20" "56/20" "60/20" "64/20" "100/20"
							"104/20" "108/20" "112/20" "116/20" "120/20" "124/20" "128/20" "132/20"
							"136/20" "140/20" "144/20" "149/20" "153/20" "157/20" "161/20" "165/20" )
						;;
					"2G20")
						radio_chanspec=( "1" "2" "3" "4" "5" "6" "7" "8" "9" "10" "11" "12" "13" "14" )
						;;
				esac
			fi
		else
			# Run only base channels for all other frame and bw modes
			radio_chanspec=`readBaseChannels $bw`
		fi
		burst_chanspec=( ${radio_chanspec[@]} )
		subband=0
	elif [ $bw == "20IN160" -o $bw == "40IN160" -o "$bw" == "80IN160" -o\
		$bw == "20IN80" -o $bw == "40IN80" -o "$bw" == "20IN40" ]; then
		# These are sub-band modes, having burst different and radio chanspec
		# Run only base channels for all other frame and bw modes
		subbandMode $bw
		radio_chanspec=`readBaseChannels $radioBW`
		chan_no=`getChanNo $radio_chanspec`
		burst_chanspec="$chan_no/$burstBW"
		subband=1
	else
		printv "Unsupported mode"
		exit
	fi

	# set no. of measurement frames per run
	case $bw in
		"160")
			no_meas_frames=11
			;;
		"80"|"80IN160")
			no_meas_frames=14
			;;
		"40"|"40IN80"|"40IN160")
			no_meas_frames=24
			;;
		"20"|"2G20"|"20IN80"|"20IN40"|"20IN160")
			no_meas_frames=31
			;;
	esac

	if [[ $typ == "ntb" ]]; then
			no_meas_frames=12
	fi

	if [ "$bw" = "2G20" -o "$bw" == "2G40" ]; then
		is2g=1
		country="JP"
	else
		is2g=0
		country="US"
	fi

	printv "Configuration:"
	printv "   Radio chanspecs: ${radio_chanspec[@]}"
	printv "   Burst chanspecs: ${burst_chanspec[@]}"
	printv "   subband: $subband no_meas_frames: $no_meas_frames"
	printv "   2G: $is2g Country: $country"
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Log folder configuration, arg: {folder_name}
createLogFolder () {
	mkdir -p logs
	folder_name=$1
	mkdir -p $folder_name

	if [ "$folder_name" = "" ]; then
		echo "No logs folder provided: Exit"
		exit
	else
		rm -rf $folder_name/*
	fi
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# File name configuration, arg: {burst_chan}
fileConfig () {
	chan_name=${1/\//_}
	iovar_file="res_"$chan_name".txt"
	iovar_file_ext="res_"$chan_name"_extracted.txt"
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Reset device, arg: {dev_id assoc}
resetDevice () {
	adb -s $1 shell wl -i $g_2g_intf down
	adb -s $1 shell wl -i $g_5g_intf down
#	adb -s $1 shell wl -i wl2 down
	adb -s $1 shell wl -i wl0 assert_type 3
	adb -s $1 shell wl -i wl1 assert_type 3
	adb -s $1 shell wl -i wl2 assert_type 3
#	adb -s $1 shell wl -i wl2 psmwd_phytxerr 1
#	adb -s $1 shell killall debug_monitor
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# To read AP interface arg: {interface_create_file ap_if}
getAPintf () {
	# Update the AP interface based on the interface id created
	ap_if=`cat $1 | grep ifname | cut -d":" -f2 | cut -d" " -f2`
}
# Setup Soft-AP, arg: {dev_id chan frameConfig bwConfig}
setupSoftAP () {
	dev=$1
	chan=$2
	frameConfig=$3
	bwConfig=$4
	typ=$5

	# EAP: set target/responder EAP interface; check for 2G or 5G
	#ap_if="eth2"
	resp_intf_2g=$g_2g_intf
	resp_intf_5g=$g_5g_intf
	if [ "$bwConfig" = "2G20" -o "$bwConfig" == "2G40" ]; then
		ap_if=$resp_intf_2g
		peer_mac=$responder_mac_2g
		adb -s $dev shell wl -i $resp_intf_5g down
		adb -s $dev shell wl -i $ap_if 2g_rate auto
	else
		peer_mac=$responder_mac_5g
		ap_if=$resp_intf_5g
                adb -s $dev shell wl -i $resp_intf_2g down
	fi
	#adb -s $dev shell wl interface_create ap -m 00:12:32:45:76:85
	# EAP: change for AP responder that is already created, just change BSSID:
	adb -s $dev shell wl -i $ap_if down
	if [ "$bwConfig" = "2G20" -o "$bwConfig" == "2G40" ]; then
		echo "bwConfig : $bwConfig"
		adb -s $dev shell wl -i $ap_if band b
		adb -s $dev shell wl -i $ap_if vht_features 3
		adb -s $dev shell wl -i $ap_if country ALL
		#adb -s $dev shell wl -i $ap_if country JP
	else
		adb -s $dev shell wl -i $ap_if band a
		adb -s $dev shell wl -i $ap_if country ALL
		adb -s $dev shell wl -i $ap_if dfs_preism 0

	fi
	adb -s $dev shell wl -i $ap_if cur_etheraddr $peer_mac
	#sleep 0.5
	if [[ "$bwConfig" == *"160" ]]; then
		adb -s $dev shell wl -i $ap_if bw_cap 5g 15
	else
		adb -s $dev shell wl -i $ap_if bw_cap 5g 7
	fi
	echo "chan: $chan"
	adb -s $dev shell wl -i $ap_if chanspec $chan
	adb -s $dev shell wl -i $ap_if ftm enable
	#sleep 0.5
	adb -s $dev shell wl -i $ap_if up
	sleep 0.2
	adb -s $dev shell wl -i $ap_if ssid "testftmOTA"
	#sleep 0.5
	#adb -s $dev shell wl -i $ap_if status

	if [ "bwConfig" = "2G20" -o "$bwConfig" == "2G40" ]; then
		adb -s $dev shell wl -i $ap_if 2g_rate auto
	else
		adb -s $dev shell wl -i $ap_if 5g_rate auto
	fi
	# For legacy case, just the ACK frame format is modified and K-value is extracted from it
	# Change the VHT FTM MCS rate to get different ACK rate (6/non-6Mbps)
	# Force VHT-MCS0 for FTM to get 6Mbps legacy ACK
	if [ "$frameConfig" = "LEG6" ]; then
		adb -s $dev shell wl -i $ap_if 5g_rate -v 0
		adb -s $dev shell wl -i $ap_if 2g_rate -v 0
	# Force VHT-MCS3 for FTM to get 24Mbps legacy ACK
	elif [ "$frameConfig" = "LEGNON6" ]; then
		adb -s $dev shell wl -i $ap_if 5g_rate -v 3
		adb -s $dev shell wl -i $ap_if 2g_rate -v 3
	# Force HT MCS0 for FTM, ACK is LEG6
	elif [ "$frameConfig" = "HTM0" ]; then
		adb -s $dev shell wl -i $ap_if 5g_rate -h 0
		adb -s $dev shell wl -i $ap_if 2g_rate -h 0
	# Force HT NON MCS0 for FTM, ACK is LEGNON6
	elif [  "$frameConfig" = "HTNONM0" ]; then
		adb -s $dev shell wl -i $ap_if 5g_rate -h 3
		adb -s $dev shell wl -i $ap_if 2g_rate -h 3
	fi

	adb -s $dev shell wl -i $ap_if ftm tune 2 -k $g_kval
	if [[ $typ == "mc" ]]; then
		adb -s $dev shell wl -i $ap_if ftm tune 2 -c $g_rcore
		if [ $avb -eq 1 ]; then
			adb -s $dev shell wl -i $ap_if ftm $typ config options +avb-ts
		else
			adb -s $dev shell wl -i $ap_if ftm $typ config options -avb-ts
		fi
	fi
	adb -s $dev shell wl -i $ap_if scansuppress 1
	adb -s $dev shell wl -i $ap_if ftm $typ config ftm-sep 50ms
	adb -s $dev shell wl -i $ap_if ftm $typ config num-ftm 31
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Cleanup soft-ap interface, arg: {dev_id}
cleanupSoftAP () {
	#getAPintf tmp_ap_intf.txt ap_if
	#adb -s $1 shell wl -i $ap_if interface_remove
	#rm -rf tmp_ap_intf.txt
	adb -s $1 shell wl scansuppress 0
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Join AP (associate), arg: {dev_id interface}
joinAP () {
	adb -s $1 shell wl -i $2 join testftm
	sleep 6
	adb -s $1 shell wl -i $2 status > assoc_status.txt
	if [[ `cat assoc_status.txt` ==  *"BSSID"* ]]; then
		printv "Assoc successful"
	else
		printv "Checking status again"
		sleep 4
		adb -s $1 shell wl -i $2 status > assoc_status.txt
		if [[ `cat assoc_status.txt` ==  *"BSSID"* ]]; then
			printv "Assoc successful"
		else
			printv "Retrying assoc"
			adb -s $1 shell wl -i $2 join testftm
			sleep 10
			adb -s $1 shell wl -i $2 status > assoc_status.txt
			if [[ `cat assoc_status.txt` ==  *"BSSID"* ]]; then
				printv "Assoc successful"
			else
				printv "Assoc failed"
			fi
		fi
	fi
	rm -rf assoc_status.txt
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Disassociate with the AP, arg: {dev_id interface}
disassocAP () {
	adb -s $1 shell wl -i $2 disassoc
	sleep 1
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Trigger Ranging Protocol, arg: {dev chan frameConfig no_meas out_file interface assoc}
triggerRanging () {
	dev=$1
	chan=$2
	frameConfig=$3
	no_meas=$4
	out_file=$5
	intf=$6
	assoc=$7
	typ=$8

	#EAP: move delete to be called before start
	adb -s $dev shell wl -i $intf ftm $typ 199 delete
	#sleep 0.1
	#randmac="+randmac" # Required
	#randmac="" # Required
	# Disable randmac feature for sub-band cases (as it is done in assoc)
	#if [ $assoc -eq 1 ]; then
	#	randmac=""
	#else
	#	randmac="+randmac"
	#fi

	# Force Legacy ACK to generate legacy offsets
	if [ "$frameConfig" = "LEG6" -o "$frameConfig" = "LEGNON6" ]; then
		# Disable VHT ACK feature
		vhtack="-auto-vhtack"
	else
		vhtack="+auto-vhtack"
	fi

	if [[ $typ == "mc" ]]; then
		adb -s $dev shell wl -i $intf ftm $typ 199 config options +rtt-detail -pre-scan +initiator $vhtack
		adb -s $dev shell wl -i $intf ftm $typ 199 config num-ftm $no_meas
		adb -s $dev shell wl -i $intf ftm $typ 199 config peer $peer_mac
# 5G-HE:
		if [ $avb -eq 0 ]; then
			if [ $g_he -eq 1 ]; then
				adb -s $dev shell wl -i $intf ftm $typ 199 config ratespec 0x3000810
			fi
		fi
		adb -s $dev shell wl -i $intf ftm $typ 199 start
		sleep 0.3
		adb -s $dev shell wl -i $intf ftm $typ 199 result >> $out_file
        echo $frameConfig $chan
		adb -s $dev shell wl -i $intf ftm $typ 199 result
	elif [[ $typ == "ntb" ]]; then
		echo "Session is NTB"
		adb -s $dev shell wl -i $intf ftm $typ 199 config options +initiator +rtt-detail +no-tsf-sync;
		adb -s $dev shell wl -i $intf ftm $typ 199 config peer $peer_mac
		#adb -s $dev shell wl -i $intf ftm $typ 199 config peer 00:90:4C:59:C2:14
		adb -s $dev shell wl -i $intf ftm $typ 199 config chanspec $burst_chan;
		adb -s $dev shell wl -i $intf ftm $typ 199 config num-ftm $no_meas;
		adb -s $dev shell wl -i $intf ftm config debug-mask 0xfffff7ff;
		#adb -s $dev shell wl -i $intf ftm $typ 199 info;
		#adb -s $dev shell wl -i $intf dump ftm_hw;

		#adb -s $dev shell wl msglevel +apsta +inf +prpkt
		adb -s $dev shell wl -i $intf ftm $typ 199 start;
		#adb -s $dev shell wl msglevel +apsta -inf -prpkt
#		for (( iter=0; $iter < $no_meas; iter++))
#		do
#			ftm_res=$(adb -s $dev shell wl -i $intf ftm $typ 199 result);
#			sleep 0.1;
#		done
		sleep 0.8;
		echo "burst chan: $burst_chan"
		adb -s $dev shell wl -i $intf ftm $typ 199 result
		adb -s $dev shell wl -i $intf ftm $typ 199 result >> $out_file
#		sleep 0.2
		#adb -s $dev shell wl -i $intf dump ftm_hw;
		#adb -s $dev shell wl -i $intf ftm counters;

	fi
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Extract the wl iovar log files, arg: {folder_name result_file}
extractIovarFile() {
	# Process the iovar file, and save the important data
	# create temp files to store the data
	typ=$3
	#set -x
	rm -rf temp
	mkdir temp
	raw_temp='temp/0000.txt'
	rtt_temp='temp/0001.txt'
	rssi_temp='temp/0002.txt'
	std_temp='temp/0003.txt'

	if [[ $typ == "mc" ]]; then
		rm -rf $raw_temp;cat $1/$2 | grep 'avg_rtt' > $raw_temp
		rm -rf $rtt_temp;
		if [ $timeunits = 'ps' ]; then
			cat $raw_temp | cut -d " " -f 11 | cut -d "=" -f 2 | cut -d "p" -f 1 > $rtt_temp
		else
			cat $raw_temp | cut -d " " -f 11 | cut -d "=" -f 2 | cut -d "n" -f 1 > $rtt_temp
		fi
		rm -rf $rssi_temp;cat $raw_temp | cut -d " " -f 10 | cut -d "=" -f 2 > $rssi_temp
		rm -rf $std_temp;cat $raw_temp | cut -d " " -f 14 > $std_temp

		cat $rtt_temp $rssi_temp $std_temp
		raw_temp_1='temp/0101.txt'
		dist_temp='temp/0102.txt'
		valid_meas_temp='temp/0103.txt'
		no_meas_temp='temp/0104.txt'

		rm -rf $raw_temp_1;cat $1/$2 | grep 'avg_dist' > $raw_temp_1
		rm -rf $dist_temp;cat $raw_temp_1 | cut -d "=" -f 2 | cut -d "m" -f 1 > $dist_temp
		rm -rf $valid_meas_temp;cat $raw_temp_1 | cut -d " " -f 10 | cut -d "=" -f 2 > $valid_meas_temp
		rm -rf $no_meas_temp;cat $raw_temp_1 | cut -d " " -f 11 | cut -d "=" -f 2 > $no_meas_temp

		# Create a log file with all the parameters placed in columns
		if [ $timeunits = 'ps' ]; then
			echo "RTT(ps) Distance(m) std(ns) RSSI validFTM nFTM">> $1/$iovar_file_ext
		else
			echo "RTT(ns) Distance(m) std(ns) RSSI validFTM nFTM">> $1/$iovar_file_ext
		fi
		paste $rtt_temp $dist_temp $std_temp $rssi_temp $valid_meas_temp $no_meas_temp >> $1/$iovar_file_ext
	elif [[ $typ == "ntb" ]]; then
		#echo "Session type: $typ iovar_file_ext : $iovar_file_ext"
		rm -rf $raw_temp;cat $1/$2 | grep 'rtt_mean' > $raw_temp
		rm -rf $rtt_temp;
		if [ $timeunits = 'ps' ]; then
			cat $raw_temp | cut -d " " -f 10  > $rtt_temp
		else
			cat $raw_temp | cut -d " " -f 10  > $rtt_temp
		fi
		rm -rf $std_temp;cat $raw_temp | cut -d " " -f 13 | sed 's/,//g' > $std_temp

		rm -rf $rssi_temp;
		cat $1/$2 | grep 'rssi_mean' > $raw_temp
		cat $raw_temp | cut -d " " -f 10  > $rssi_temp

		cat $rtt_temp $rssi_temp $std_temp
		raw_temp_1='temp/0101.txt'
		dist_temp='temp/0102.txt'
		valid_meas_temp='temp/0103.txt'
		no_meas_temp='temp/0104.txt'

		rm -rf $raw_temp_1;cat $1/$2 | grep 'rtt_mean' > $raw_temp_1
		rm -rf $dist_temp;cat $raw_temp_1 | cut -d " " -f 15  > $dist_temp
		rm -rf $raw_temp_1;cat $1/$2 | grep 'num_meas' > $raw_temp_1
		rm -rf $valid_meas_temp;cat $raw_temp_1 | cut -d " " -f 12 > $valid_meas_temp
		rm -rf $no_meas_temp;cat $raw_temp_1 | cut -d " " -f 10 | cut -d "/" -f 2 | sed 's/,//g' > $no_meas_temp

		# Create a log file with all the parameters placed in columns
		if [ $timeunits = 'ps' ]; then
			echo "RTT(ps) Distance(m) std(ns) RSSI validFTM nFTM">> $1/$iovar_file_ext
		else
			echo "RTT(ns) Distance(m) std(ns) RSSI validFTM nFTM">> $1/$iovar_file_ext
		fi
		paste $rtt_temp $dist_temp $std_temp $rssi_temp $valid_meas_temp $no_meas_temp >> $1/$iovar_file_ext
	fi
}
# Compute Total delay value, arg: {folder_name iovar_file radio_channel burst_channel bwConfig}
computeTotalDelay () {
	typ=$6
	extractIovarFile $1 $2 $typ
	# Compute total delay value using RTT(ns) and actual distance
	rtt_arr=( $(cat $rtt_temp) )
	std_d_arr=( $(cat $std_temp) )

	# Put limit on std. dev
	if [[ $typ == "mc" ]]; then
		std_d_limit=100
	elif [[ $typ == "ntb" ]]; then
		std_d_limit=5000
	fi

	# find average of all the delay values
	loop_idx=0
	avg_rtt=0
	no_samp=0
	for rtt in ${rtt_arr[@]}
	do
		# Read standard dev.
		std_d=${std_d_arr[$loop_idx]}
		std_d=`echo $std_d | cut -d"." -f1`
		loop_idx=`expr $loop_idx + 1`

		# Consider only valid RTT values
		if [ "$rtt" != "0TU" ]; then
			if [ $rtt -gt 0 ]; then
				if [ $std_d -lt $std_d_limit ]; then
					avg_rtt=`expr $avg_rtt + $rtt`
					no_samp=`expr $no_samp + 1`
				fi
			fi
		fi
	done
	if [ $avg_rtt -gt 0 ]; then
		# PHYTS mode has kvalues in ps format directly
		# AVB mode has kvalues in ns format
		if [ $avb -eq 1 ]; then
			if [ $timeunits = 'ps' ]; then
				avg_rtt=`echo $avg_rtt/1000 | bc -l`
			fi
		fi
		avg_rtt=`echo $avg_rtt/$no_samp | bc -l`
	else
		avg_rtt=0
	fi
	# Compute actual RTT value, based on the distance provided as input
	if [ $avb -eq 1 ]; then
		actual_rtt=`echo 6.673285*$actual_dist | bc -l`
	else
		actual_rtt=`echo 6.673285*$actual_dist*1000 | bc -l`
	fi
	printv "Total Delay = $avg_rtt, Actual RTT = $actual_rtt"
	total_delay=`echo $avg_rtt-$actual_rtt | bc -l`
	printv " Radio_Channel = $3, Burst_Channel = $4, Total Delay = $total_delay, NoSampAverage = $no_samp"
	echo " Radio_Channel = $3, Burst_Channel = $4, Total Delay = $total_delay, NoSampAverage = $no_samp" >> "$1/$delay_value_file"
	# delete temp folder
	rm -rf temp
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Clear dmesg logs, arg: {dev_id}
clearDmesg () {
	adb -s $1 shell dmesg -c
}
# Read dmesg logs, arg: {dev_id folder_name chan_name}
readDmesg () {
	adb -s $1 shell dmesg > $2/"$3"_dmesg_"$1".txt
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
enableLogs () {
	if [ $2 -eq 1 ]; then
		adb -s $1 shell wl msglevel +error +apsta -scan -inform
#		adb -s $1 shell wl msglevel error
		#adb -s $1 shell dhd -i wlan0 dconpoll 1
		#adb -s $1 shell dhd -i wlan0 wdtick 1
		#adb -s $1 shell dhd -i wlan0 msglevel +event +bta +error +wl +msgtrace +firmwarelog
		# Proxd log tags
		#adb -s $1 shell wl event_log_tag_control 125 3 LOG
		#adb -s $1 shell wl event_log_tag_control 125 1 LOG
		#adb -s $1 shell wl event_log_tag_control 124 3 LOG
		#adb -s $1 shell wl event_log_tag_control 124 1 LOG
		#adb -s $1 shell wl event_log_tag_control 123 3 LOG
		#adb -s $1 shell wl event_log_tag_control 123 1 LOG
	fi
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# set country, arg:{resp_id init_id}
setCountry () {
	#EAP: set country only for 2G interface

	initiator_intf_2g=$g_2g_intf
	responder_intf_2g=$g_2g_intf
	#EAP: setting country requires wl down first
	adb -s $1 shell wl -i $responder_intf_2g down
	adb -s $2 shell wl -i $initiator_intf_2g down

#	adb -s $1 shell wl -i $responder_intf_2g band b
#	adb -s $2 shell wl -i $initiator_intf_2g band b
	# To enable all 2G channels
	# Tried using JPN country for 2G but result was bad on 43694
	adb -s $1 shell wl -i $responder_intf_2g country ALL
	adb -s $2 shell wl -i $initiator_intf_2g country ALL
	#adb -s $1 shell wl -i $responder_intf_2g country JP
	#adb -s $2 shell wl -i $initiator_intf_2g country JP

	#EAP: setting country requires wl down first
#	adb -s $1 shell wl -i $responder_intf_2g up
#	adb -s $2 shell wl -i $initiator_intf_2g up
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# set STA Interface: {dev_id burst_chan intf}
setStaInterface () {
	chan_no=`getChanNo $2`
	if [ $chan_no -le 14 ]
	then
		adb -s $1 shell wl interface_create sta -c 1 > tmp_sta_intf.txt
		intf=`cat tmp_sta_intf.txt | grep ifname | cut -d":" -f2 | cut -d" " -f2`
	else
		intf="wlan0"
	fi
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Cleanup STA interface: {dev_id intf}
cleanupStaInterface () {
	if [[ `echo $intf` != "wlan0" ]]; then
		adb -s $1 shell wl -i $intf interface_remove
		rm tmp_sta_intf.txt
	fi
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Check whether the channel is DFS or not : {radio_chan}
checkDFS () {
	radio_chan=$1
	dfs_ch_start=50
	dfs_ch_end=144
	chan_no=`getChanNo $radio_chan`
	chan_bw=`getchanBW $radio_chan`
	# All 5G 160MHz channels has DFS overlapping
	if [ $chan_bw -eq 160 ]; then
		dfs_ch=1
	# Check whether the channel is DFS or not
	elif [ $chan_no -ge $dfs_ch_start ] && [ $chan_no -le $dfs_ch_end ]; then
		dfs_ch=1
	else
		dfs_ch=0
	fi
	printv "DFS channel: $dfs_ch"
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Execute main loop
main "$@"; exit
#-------------------------------------------------------------------------------------------------#
