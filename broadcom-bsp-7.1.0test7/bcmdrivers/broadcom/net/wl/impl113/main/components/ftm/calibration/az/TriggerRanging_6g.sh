#!/bin/bash
###################################################################
# Script Name   : sh TriggerRanging_6g.sh <init_ip> <resp_ip> <actual_distance_between_devices_in_m> <bwConfig> <frameConfig> <log_folder> <result_file> <no_loop> <avb/phyts> <typ>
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
# $Id: TriggerRanging_6g.sh 879318 2026-09-18 20:17:53Z $
###################################################################
if [ $# -ne 10 ]; then
	echo
	echo "Usage  : ./TriggerRanging_6g.sh <init_IP> <resp_IP> <Act.Dist. b/w devices in m> <bwConfig> <frameConfig> <log/file> <result.txt> <no_loop> <avb/phyts> <typ>"
	echo "Example: ./TriggerRanging_6g.sh 192.168.1.5 192.168.1.1 2 80 VHT logs/VHT80 res_delay_value.txt 100 0 az"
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
avb=$9			# 1-> Force AVB timestamping 0-> Fallback to default PHYTS mode on supported bws
typ=${10}

# RTT time units
timeunits='ps' # ps, ns
# debug variables
verbose=0
debug=0
debug_init=1
debug_resp=1
#47623 has 6g=wl1
#43794 has 6g=wl0
#47722 has 6g=wl0
g_6g_intf="wl0"
responder_mac_6g="00:12:34:56:66:aa"
initiator_mac="00:66:99:99:99:88"
g_cms=1
g_icore=255
g_rcore=255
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

	assoc=0
	setParameters $bwConfig $frameConfig $typ

	printv "Run Calibration across each supported radio channel"
	for ((index=0;index<${#radio_chanspec[@]};index++))
	do
		radio_chan=${radio_chanspec[$index]}
		burst_chan=${burst_chanspec[$index]}

		# Check whether DFS channel
		resetDevice $r_id $assoc
		resetDevice $i_id $assoc

		fileConfig $burst_chan

		peer_mac=$responder_mac_6g
		# Setup soft AP -> Responder
		printv "Configuring AP responder"
		setupSoftAP $r_id $radio_chan $frameConfig $bwConfig $typ

		# Setup STA -> Initiator
		#intf="wlan0"
		#setStaInterface $i_id $burst_chan $intf

		# EAP: change interface names
		intf_6g=$g_6g_intf
		intf=$intf_6g

		adb -s $i_id shell wl -i $intf down
#		adb -s $i_id shell wl -i $intf apsta 0
		adb -s $i_id shell wl -i $intf ftm enable
		adb -s $i_id shell wl -i $intf band 6g
		adb -s $i_id shell wl -i $intf country ALL

		if [ "$bwConfig" == "160" ]; then
			adb -s $i_id shell wl -i $intf bw_cap 6g 15
		else
			adb -s $i_id shell wl -i $intf bw_cap 6g 7
		fi
		adb -s $i_id shell wl -i $intf chanspec $burst_chan
		adb -s $i_id shell wl -i $intf cur_etheraddr $initiator_mac
		adb -s $i_id shell wl -i $intf up
		adb -s $i_id shell wl -i $intf ssid "testftmOTAinitiator"

		#if [ $assoc -eq 1 ]; then
			#printv "Associate with SoftAP"
			#joinAP $i_id $intf
		#fi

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

			#if [ "$frameConfig" = "LEG6" -o "$frameConfig" = "LEGNON6" ]; then
			#	adb -s $i_id shell wl -i $intf ftm tune 2 -b 0
			#else
			#	adb -s $i_id shell wl -i $intf ftm tune 2 -b 1
			#fi

	#		adb -s $i_id shell wl -i $intf ftm $typ config burst-duration 128
	#		adb -s $i_id shell wl -i $intf ftm $typ config burst-timeout 128
		fi

		adb -s $i_id shell wl -i $intf ftm $typ config num-ftm $no_meas_frames
		adb -s $i_id shell wl -i $intf ftm $typ config chanspec $burst_chan
		adb -s $i_id shell wl -i $intf ftm $typ config peer $peer_mac

		if [[ $typ == "mc" ]]; then
			if [ $avb -eq 1 ]; then
				adb -s $i_id shell wl -i $intf ftm $typ config options +avb-ts
			else
				adb -s $i_id shell wl -i $intf ftm $typ config options -avb-ts
			fi
		elif [[ $typ == "ntb" ]]; then
			#adb -s $i_id shell wl -i $intf ftm $typ 1 config options +initiator +rtt-detail +no-tsf-sync;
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
			echo ""
			echo "**** Loop Count : ${i} ****"
			echo ""
		    i=`expr $i + 1	`
			printf "."
		done
		echo ""

		# Disassociate with Soft-AP
		#if [ $assoc -eq 1 ]; then
			#printv "Disassoc with SoftAP"
			#disassocAP $i_id $intf
		#fi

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
# set test parameters, arg: {BW FrameType}
setParameters () {
	bw=$1
	frame=$2
	subband=0
	typ=$3
	# Supported radio and burst channels for a particular BW mode
	case $frame in
		"HE")
			# Run all channels for VHT frames (default setting)
			case $bw in
				# Taking only one primary band, as the delay value is same for all others
				"160")
					radio_chanspec=( "6g1/160" "6g33/160" "6g65/160" "6g97/160"
						"6g129/160" "6g161/160" "6g193/160" )

					burst_chanspec=( ${radio_chanspec[@]} )
					;;
				"80")
					radio_chanspec=( "6g1/80" "6g17/80" "6g33/80" "6g49/80" "6g65/80"
						"6g81/80" "6g97/80" "6g113/80" "6g129/80" "6g145/80"
						"6g161/80" "6g177/80" "6g193/80" "6g209/80" )
					burst_chanspec=( ${radio_chanspec[@]} )
					;;
				"40")
					radio_chanspec=( "6g1/40" "6g9/40" "6g17/40" "6g25/40" "6g33/40"
						"6g41/40" "6g49/40" "6g57/40" "6g65/40" "6g73/40"
						"6g81/40" "6g89/40" "6g97/40" "6g105/40" "6g113/40"
						"6g121/40" "6g129/40" "6g137/40" "6g145/40" "6g153/40"
						"6g161/40" "6g169/40" "6g177/40" "6g185/40" "6g193/40"
						"6g201/40" "6g209/40" "6g217/40" "6g225/40" )
					burst_chanspec=( ${radio_chanspec[@]} )
					;;
				"20")
					radio_chanspec=( "6g1" "6g5" "6g9" "6g13" "6g17"
						"6g21" "6g25" "6g29" "6g33" "6g37"
						"6g41" "6g45" "6g49" "6g53" "6g57"
						"6g61" "6g65" "6g69" "6g73" "6g77"
						"6g81" "6g85" "6g89" "6g93" "6g97"
						"6g101" "6g105" "6g109" "6g113" "6g117"
						"6g121" "6g125" "6g129" "6g133" "6g137"
						"6g141" "6g145" "6g149" "6g153" "6g157"
						"6g161" "6g165" "6g169" "6g173" "6g177"
						"6g181" "6g185" "6g189" "6g193" "6g197"
						"6g201" "6g205" "6g209" "6g213" "6g217"
						"6g221" "6g225" "6g229" "6g233")
					burst_chanspec=( ${radio_chanspec[@]} )
					;;
			esac
			;;
	esac
	# set no. of measurement frames per run
	case $bw in
		"160")
			no_meas_frames=11
			;;
		"80")
			no_meas_frames=17
			;;
		"40"|"40IN80")
			no_meas_frames=24
			;;
		"20"|"2G20"|"20IN80"|"20IN40")
			no_meas_frames=31
			;;
	esac

	if [[ $typ == "ntb" ]]; then
			no_meas_frames=12
	fi
}
# Log folder configuration, arg: {folder_name}
createLogFolder () {
	mkdir -p logs_6g
	folder_name=$1
	mkdir -p $folder_name

	if [ "$folder_name" = "" ]; then
		echo "No logs folder provided: Exit"
		exit
	else
		rm -rf $folder_name/*
	fi
}
# File name configuration, arg: {burst_chan}
fileConfig () {
	chan_name=${1/\//_}
	iovar_file="res_"$chan_name".txt"
	iovar_file_ext="res_"$chan_name"_extracted.txt"
}
# Reset device, arg: {dev_id subband}
resetDevice () {
	adb -s $1 shell wl -i $g_6g_intf down
#	adb -s $1 shell wl -i wl1 down
#	adb -s $1 shell wl -i wl2 down
#	adb -s $1 shell wl -i wl0 assert_type 3
#	adb -s $1 shell wl -i wl1 assert_type 3
#	adb -s $1 shell wl -i wl2 assert_type 3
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
# Setup Soft-AP, arg: {dev_id chan frameConfig is2g}
setupSoftAP () {
	dev=$1
	chan=$2
	frameConfig=$3
	bwConfig=$4
	typ=$5

	resp_intf_6g=$g_6g_intf
	peer_mac=$responder_mac_6g
	ap_if=$resp_intf_6g
	#adb -s $dev shell wl interface_create ap -m 00:12:32:45:76:85
	# EAP: change for AP responder that is already created, just change BSSID:
	adb -s $dev shell wl -i $ap_if down
	adb -s $dev shell wl -i $ap_if band 6g
	adb -s $dev shell wl -i $ap_if country ALL
	adb -s $dev shell wl -i $ap_if cur_etheraddr $peer_mac
	#sleep 0.5
	if [ "$bwConfig" == "160" ]; then
		adb -s $dev shell wl -i $ap_if bw_cap 6g 15
	else
		adb -s $dev shell wl -i $ap_if bw_cap 6g 7
	fi
	adb -s $dev shell wl -i $ap_if chanspec $chan
	adb -s $dev shell wl -i $ap_if ftm enable
	#sleep 0.5
	adb -s $dev shell wl -i $ap_if up
	sleep 0.2
	adb -s $dev shell wl -i $ap_if ssid "testftmOTA"
	#sleep 0.5
	#adb -s $dev shell wl -i $ap_if status

	adb -s $dev shell wl -i $ap_if 6g_rate auto
	# For legacy case, just the ACK frame format is modified and K-value is extracted from it
	# Change the VHT FTM MCS rate to get different ACK rate (6/non-6Mbps)
	# Force VHT-MCS0 for FTM to get 6Mbps legacy ACK
	if [ "$frameConfig" = "LEG6" ]; then
		adb -s $dev shell wl -i $ap_if 6g_rate -v 0
	# Force VHT-MCS3 for FTM to get 24Mbps legacy ACK
	elif [ "$frameConfig" = "LEGNON6" ]; then
		adb -s $dev shell wl -i $ap_if 6g_rate -v 3
	# Force HT MCS0 for FTM, ACK is LEG6
	elif [ "$frameConfig" = "HTM0" ]; then
		adb -s $dev shell wl -i $ap_if 6g_rate -h 0
	# Force HT NON MCS0 for FTM, ACK is LEGNON6
	elif [  "$frameConfig" = "HTNONM0" ]; then
		adb -s $dev shell wl -i $ap_if 6g_rate -h 3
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
# Trigger Ranging Protocol, arg: {dev chan frameConfig no_meas out_file interface subband}
triggerRanging () {
	dev=$1
	chan=$2
	frameConfig=$3
	no_meas=$4
	out_file=$5
	intf=$6
	subband=$7
	typ=$8

	#EAP: move delete to be called before start
	adb -s $dev shell wl -i $intf ftm $typ 6 delete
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
		adb -s $dev shell wl -i $intf ftm $typ 6 config options +rtt-detail -pre-scan +initiator $vhtack
		adb -s $dev shell wl -i $intf ftm $typ 6 config num-ftm $no_meas
		adb -s $dev shell wl -i $intf ftm $typ 6 config peer $peer_mac
	# 5G-HE:
		adb -s $dev shell wl -i $intf ftm $typ 6 start
		sleep 0.3
		adb -s $dev shell wl -i $intf ftm $typ 6 result >> $out_file
			echo $frameConfig $chan
		adb -s $dev shell wl -i $intf ftm $typ 6 result
	elif [[ $typ == "ntb" ]]; then
		echo "Session is NTB"
		adb -s $dev shell wl -i $intf ftm $typ 6 config options +initiator +rtt-detail +no-tsf-sync;
		adb -s $dev shell wl -i $intf ftm $typ 6 config peer $peer_mac
		#adb -s $dev shell wl -i $intf ftm $typ 6 config peer 00:90:4C:59:C2:14
		adb -s $dev shell wl -i $intf ftm $typ 6 config chanspec $burst_chan;
		adb -s $dev shell wl -i $intf ftm $typ 6 config num-ftm $no_meas;
		adb -s $dev shell wl -i $intf ftm config debug-mask 0xfffff7ff;
		#adb -s $dev shell wl -i $intf ftm $typ 6 info;
		#adb -s $dev shell wl -i $intf dump ftm_hw;

		#adb -s $dev shell wl msglevel +apsta +inf +prpkt
		adb -s $dev shell wl -i $intf ftm $typ 6 start;
		#adb -s $dev shell wl msglevel +apsta -inf -prpkt
#		for (( iter=0; $iter < $no_meas; iter++))
#		do
#			ftm_res=$(adb -s $dev shell wl -i $intf ftm $typ 6 result);
#			sleep 0.1;
#		done
		sleep 0.8;
		echo "burst chan: $burst_chan"
		adb -s $dev shell wl -i $intf ftm $typ 6 result
		adb -s $dev shell wl -i $intf ftm $typ 6 result >> $out_file
#		sleep 0.2
		#adb -s $dev shell wl -i $intf dump ftm_hw;
		#adb -s $dev shell wl -i $intf ftm counters;

	fi
}

# Extract the wl iovar log files, arg: {folder_name result_file}
extractIovarFile() {
	# Process the iovar file, and save the important data
	# create temp files to store the data
	typ=$3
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

		#cat $rtt_temp $rssi_temp $std_temp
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
			echo "RTT(ps) Distance(m) std(ns) RSSI validFTM" >> $1/$iovar_file_ext
		else
			echo "RTT(ns) Distance(m) std(ns) RSSI validFTM">> $1/$iovar_file_ext
		fi
		paste $rtt_temp $dist_temp $std_temp $rssi_temp $valid_meas_temp >> $1/$iovar_file_ext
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
		if [[ $bwConfig == "20" ]]; then
			std_d_limit=10000
		elif [[ $bwConfig == "40" ]]; then
			std_d_limit=5000
		else
			std_d_limit=3000
		fi
	fi

	echo "BW: $bwConfig std lim : $std_d_limit"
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

# Clear dmesg logs, arg: {dev_id}
clearDmesg () {
	adb -s $1 shell dmesg -c
}
# Read dmesg logs, arg: {dev_id folder_name chan_name}
readDmesg () {
	adb -s $1 shell dmesg > $2/"$3"_dmesg_"$1".txt
}

# Enable event logs, polling, etc, arg: {dev_id debug}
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
#setCountry () {
#}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
#set STA Interface: {dev_id burst_chan intf}
setStaInterface () {
	chan_no=`echo $2 | cut -d"/" -f1`
	if [ `echo $2 | cut -d"g" -f1` -eq 6 ]; then
		chan_6g=1
	else
		chan_6g=0
	fi

	# HE ranging only in 6g/main
	if [ $chan_6g -eq 1 ]; then
		intf="wlan0"
	elif [ $chan_no -le 14 ]; then
		adb -s $1 shell wl interface_create sta -c 1 > tmp_sta_intf.txt
		intf=`cat tmp_sta_intf.txt | grep ifname | cut -d":" -f2 | cut -d" " -f2`
	else
		intf="wlan0"
	fi
}
# Cleanup STA interface: {dev_id intf}
cleanupStaInterface () {
	if [[ `echo $intf` != "wlan0" ]]; then
		adb -s $1 shell wl -i $intf interface_remove
		rm tmp_sta_intf.txt
	fi
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Main flow
#-------------------------------------------------------------------------------------------------#
# Execute main loop
main "$@"; exit
#-------------------------------------------------------------------------------------------------#
