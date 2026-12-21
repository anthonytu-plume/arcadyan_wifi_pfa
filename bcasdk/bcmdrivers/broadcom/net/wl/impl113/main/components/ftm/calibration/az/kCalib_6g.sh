#!/bin/bash
###################################################################
# Script Name   : kCalib_6g.sh <Exec "sh kCalib_6g.sh" for more info>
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
# $Id: kCalib_6g.sh 879318 2026-09-18 20:17:53Z $
###################################################################

# sh kCalib.sh <init_ip> <resp_ip> <actual_distance_between_devices_in_m>
if [ $# -ne 5 ]; then
	echo
	echo "Usage  : ./kCalib_6g.sh <init_IP> <resp_IP> <Actual Distance b/w devices in m> <type: mc/az> <no_loop>"
	echo "Example: ./kCalib.sh 192.168.1.5 192.168.1.1 2 mc 3"
	echo "* For calibration, please define CALIBRATION in phy_ac_tof.c and recompile *"
	echo "* For calibration, also set no_loop below to 100 *"
	echo
	exit
fi
start=`date +%s`

i_id=$1 # Initiator ID
r_id=$2 # Responder ID
actual_dist=$3 # Actual distance between the devices in meters
typ=${4}
echo "typ: $typ"
if [[ $typ == "az" ]]; then
	typ="ntb"
fi

no_loop=${5} # for calibration, use 100; use smaller values for debug

avb=0

#-------------------------------------------------------------------------------------------------#
# Generate delay-values for the following cases, one after another
#-------------------------------------------------------------------------------------------------#
#he_modes_phyts=()
he_modes_phyts=( "HE_160" "HE_80" "HE_40" "HE_20" )
#he_modes_phyts=( "HE_80" )
#he_modes_phyts=( "HE_160" "HE_80" "HE_40" )
#he_modes_phyts=( "HE_160" )

#he_modes=( "HE_160" "HE_80" "HE_40" "HE_20" )
#he_modes=( "HE_80" "HE_40" "HE_20" )
#he_modes=()
all_modes_phyts=(
		"${he_modes_phyts[@]}"
	)

all_modes=(
		"${he_modes[@]}"
	)
echo "All Modes PHYTS: ${all_modes_phyts[@]}"
echo "All Modes: ${all_modes[@]}"
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# NVRAM Parameters offset positioning, using first 20MHz primary band
#-------------------------------------------------------------------------------------------------#
all_channels_6g_160=( "6g1/160" "6g33/160" "6g65/160" "6g97/160"
						"6g129/160" "6g161/160" "6g193/160" )
all_channels_6g_80=( "6g1/80" "6g17/80" "6g33/80" "6g49/80" "6g65/80"
						"6g81/80" "6g97/80" "6g113/80" "6g129/80" "6g145/80"
						"6g161/80" "6g177/80" "6g193/80" "6g209/80" )
all_channels_6g_40=( "6g1/40" "6g9/40" "6g17/40" "6g25/40" "6g33/40"
						"6g41/40" "6g49/40" "6g57/40" "6g65/40" "6g73/40"
						"6g81/40" "6g89/40" "6g97/40" "6g105/40" "6g113/40"
						"6g121/40" "6g129/40" "6g137/40" "6g145/40" "6g153/40"
						"6g161/40" "6g169/40" "6g177/40" "6g185/40" "6g193/40"
						"6g201/40" "6g209/40" "6g217/40" "6g225/40" )
all_channels_6g_20=( "6g1" "6g5" "6g9" "6g13" "6g17"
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
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Function definitions
#-------------------------------------------------------------------------------------------------#
# Get all the channel for bw_mode, arg: {bw_mode}
getAllChanList () {
	bw_mode=$1
	case $bw_mode in
		"160")
			all_chan_list=(${all_channels_6g_160[@]})
			;;
		"80")
			all_chan_list=(${all_channels_6g_80[@]})
			;;
		"40")
			all_chan_list=(${all_channels_6g_40[@]})
			;;
		"20")
			all_chan_list=(${all_channels_6g_20[@]})
			;;
	esac
}
# Parse K-value results, arg: {folder delay_value_Res}
parseResults () {
	cat $1/$2 | cut -d"," -f1 | cut -d"=" -f2 > $1/radio_channel_list.txt
	cat $1/$2 | cut -d"," -f2 | cut -d"=" -f2 > $1/burst_channel_list.txt
	cat $1/$2 | cut -d"," -f3 | cut -d"=" -f2 > $1/delay_value_list.txt

	# Read channel list into array
	index=0
	radio_channel_array=()
	burst_channel_array=()
	delay_value_array=()
	while read line ; do
	    radio_channel_array[$index]="$line"
	    index=$(($index+1))
	done < $1/radio_channel_list.txt
	index=0
	while read line ; do
	    burst_channel_array[$index]="$line"
	    index=$(($index+1))
	done < $1/burst_channel_list.txt

	# Read delay_value list into array
	index=0
	while read line ; do
	    delay_value_array[$index]="$line"
	    index=$(($index+1))
	done < $1/delay_value_list.txt
}
# Find the corresponding total delays for each channel listed above, if available in the channel list,
# find the minimum delay value and minimum delay channel, arg: {search_channels}
findMinDelayChannel () {
	search_channels=( "$@" )
	chan_idx=0
	delay_value=()

	for chan in "${search_channels[@]}"
	do
		# Search channel through the channel array, if corresponding K-value available
		index=0
		found=0
		for chan_list in "${radio_channel_array[@]}"
		do
			if [ "$chan" = "$chan_list" ]; then
				delay_value[$chan_idx]=${delay_value_array[$index]}
				# Rounding
				delay_value[$chan_idx]=`echo ${delay_value[$chan_idx]} | awk '{print ($1>=0) ? int($1+0.5) : int($1-0.5)}'`
				found=1
				if [ ${delay_value[$chan_idx]} -lt 0 ]; then
					delay_value[$chan_idx]=0;
				fi
			fi
			index=$(($index+1))
		done
		if [ $found -ne 1 ]; then
			delay_value[$chan_idx]=0;
		fi
		chan_idx=$(($chan_idx+1))
	done
	#echo "Delay value: ${delay_value[@]}"

	chan_idx=0
	min_delay=${delay_value[0]}
	for del_val in "${delay_value[@]}"
	do
		if [ $min_delay -eq 0 ]; then
			min_delay=$del_val
		fi
		# Find minimum delay value
		if [ $del_val -ne 0 ]; then
			if [ $del_val -le $min_delay ]; then
				min_delay=$del_val;
				base_chan=${search_channels[$chan_idx]}
			fi
		fi
		chan_idx=$(($chan_idx+1))
	done
}
# format and round the total delay value to k = round(total_delay/2), arg:{total_delay}
formatDelay () {
	total_delay=$1

	# Divide the total value/2 as it includes delay of two devices
	# and round the value to integer
	base_k=`echo $total_delay/2 | bc -l`
	base_k=`echo $base_k | awk '{print ($1>=0) ? int($1+0.5) : int($1-0.5)}'`
	if [[ $base_k -gt 65535 ]]; then
		echo "Restrict Base K-val to 16 bits"
		base_k=65535
	fi
}

# Find delay value string of kvalues, arg:{search_channels}
findDelayValues() {
	search_channels=( "$@" )
	chan_idx=0
	delay_value=()
	for chan in "${search_channels[@]}"
	do
		# Search channel through the channel array, if corresponding K-value available
		index=0
		found=0
		for chan_list in "${radio_channel_array[@]}"
		do
			#echo "Search $chan = $chan_list"
			if [ "$chan" = "$chan_list" ]; then
				delay_value[$chan_idx]=${delay_value_array[$index]}
				# Rounding
				delay_value[$chan_idx]=`echo ${delay_value[$chan_idx]} | awk '{print ($1>=0) ? int($1+0.5) : int($1-0.5)}'`
				found=1
				if [ ${delay_value[$chan_idx]} -lt 0 ]; then
					delay_value[$chan_idx]=0;
				fi
			fi
			index=$(($index+1))
		done
		if [ $found -ne 1 ]; then
			delay_value[$chan_idx]=0;
		fi
		chan_idx=$(($chan_idx+1))
	done

	findOffsetValues 0 1
}

# Find offset values from the base K value, arg:{base_value, offset_16bit}
findOffsetValues() {
	echo "Type: $typ"
	offsets=()
	if [ -z "$2" ]; then
		offset_16bit=0
	else
		offset_16bit=$2
	fi
	index=0
	for kval in "${delay_value[@]}"
	do
		# Find offsets from base value
		if [ $kval -ne 0 ]; then
			# As we've computed total delay for two devices
			if [[ $typ == "mc" ]]; then
				kval=`echo $kval/2 | bc -l`
			elif [[ $typ == "ntb" ]]; then
				kval=`echo $kval/200 | bc -l`
			fi
			kval=`echo $kval | awk '{print ($1>=0) ? int($1+0.5) : int($1-0.5)}'`
			dec=`expr $kval - $1`
			if [ $offset_16bit -eq 1 ]; then
				if [[ $typ == "ntb" ]]; then
					offsets[$index]=`printf "%s%d" "-" $dec`
				else
					offsets[$index]=`printf '0x%x' $dec`
				fi
			else
				offsets[$index]=`printf '0x%0.4x%0.4x' $dec $dec`
			fi
		else
			offsets[$index]=`printf '0'`
		fi
			index=$(($index+1))
	done

	offset_string=""
	first=1
	for offset in "${offsets[@]}"
	do
		if [ $first -eq 1 ]; then
			offset_string=`echo $offset`
		else
			offset_string=`echo $offset_string,$offset`
		fi
		first=0
	done

}
# Function to set the Frame/BW configuration from mode, arg:{mode}
setConfig () {
	bwConfig=`echo $1 | cut -d"_" -f2`
	frameConfig=`echo $1 | cut -d"_" -f1`
}

g_cms=1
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

# Re-init the device, arg: {dev_id}
reInitDevice () {
	mkdir -p logs_6g
	adb -s $1 shell wl ver >> logs_6g/wlver.txt
	adb -s $1 shell wl -i wl0 revinfo >> logs_6g/wlrevinfo0.txt
	adb -s $1 shell wl -i wl1 revinfo >> logs_6g/wlrevinfo1.txt
	adb -s $1 shell wl -i wl2 revinfo >> logs_6g/wlrevinfo2.txt
	adb -s $1 shell dmesg -n 1
# down all radios on the AP; only the radio under test will be set up
# disable any scan apps so scanning is not happening
	adb -s $1 shell es -i wl0 mode 0
	adb -s $1 shell es -i wl1 mode 0
	adb -s $1 shell es -i wl2 mode 0
# down any other AP radios in the test area
#	adb -s 192.168.1.24 shell wl -i wl0 down
#	adb -s 192.168.1.24 shell wl -i wl1 down
#	adb -s 192.168.1.24 shell wl -i wl2 down

}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Main flow
#-------------------------------------------------------------------------------------------------#
res_file="res_delay_value_6g.txt"
out_file="logs_6g/nvram_params_6g.txt"
out_file_pfx="logs_6g/nvram_params_6g"

rm -f $out_file
rm -f "${out_file_pfx}_bw20.txt"
rm -f "${out_file_pfx}_bw40.txt"
rm -f "${out_file_pfx}_bw80.txt"
rm -f "${out_file_pfx}_bw160.txt"

echo "Re-Init devices"
reInitDevice $r_id
reInitDevice $i_id

	#---------------------------------------------------------------------------------------------#
	# Find total delay for supported VHT modes, across all the channels
	#---------------------------------------------------------------------------------------------#
	avb=0 # Tune for PHYTS method
	for mode in ${he_modes_phyts[@]}
	do
		# Don't change main directory (use "logs_6g")
		folder="logs_6g/"$mode"_"$avb
		setConfig $mode
		echo "Config: $bwConfig $frameConfig avb:$avb type:$typ"
		echo "invoking ./TriggerRanging_6g.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $typ"
		./TriggerRanging_6g.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $typ

		# Compute K-values from the delays for all the modes and channels
		parseResults $folder $res_file
		getAllChanList $bwConfig

		findDelayValues ${all_chan_list[@]}
		case $bwConfig in
			"160")
				phyts_he6g160_kval=${offset_string[@]}
				;;
			"80")
				phyts_he6g80_kval=${offset_string[@]}
				;;
			"40")
				phyts_he6g40_kval=${offset_string[@]}
				;;
			"20")
				phyts_he6g20_kval=${offset_string[@]}
				;;
		esac

	done

#-------------------------------------------------------------------------------------------------#
# Find total delay for all the HE modes, across all the channels
#-------------------------------------------------------------------------------------------------#
for mode in ${he_modes[@]}
do
	avb=1 # Tune for AVB method
	# Don't change main directory (use "logs_6g")
	folder="logs_6g/$mode"
	setConfig $mode
	echo $bwConfig $frameConfig
	# Run for all combination for that particular mode, and generate k values
	echo "invoking ./TriggerRanging_6g.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $typ"
	./TriggerRanging_6g.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $typ
done

#-------------------------------------------------------------------------------------------------#
# Compute K-values from the delays for all the VHT modes and channels, also store the base channels for each case
#-------------------------------------------------------------------------------------------------#

for mode in ${he_modes[@]}
do
	folder="logs_6g/$mode"
	parseResults $folder $res_file
	offset_16bit=1

	case $mode in
		"HE_160")
			findMinDelayChannel "${all_channels_6g_160[@]}"
			formatDelay $min_delay
			findOffsetValues $base_k $offset_16bit
			echo "Mode:$mode, Base Channel:$base_chan, Base K:$base_k, Offsets:$offset_string"

			base_chan_6g_160=$base_chan
			base_k_6g_160=$base_k
			offsets_k_6g_160=`echo $offset_string`
			;;
		"HE_80")
			findMinDelayChannel "${all_channels_6g_80[@]}"
			formatDelay $min_delay
			findOffsetValues $base_k $offset_16bit
			echo "Mode:$mode, Base Channel:$base_chan, Base K:$base_k, Offsets:$offset_string"

			base_chan_6g_80=$base_chan
			base_k_6g_80=$base_k
			offsets_k_6g_80=`echo $offset_string`
			;;
		"HE_40")
			findMinDelayChannel "${all_channels_6g_40[@]}"
			formatDelay $min_delay
			findOffsetValues $base_k $offset_16bit
			echo "Mode:$mode, Base Channel:$base_chan, Base K:$base_k, Offsets:$offset_string"

			base_chan_6g_40=$base_chan
			base_k_6g_40=$base_k
			offsets_k_6g_40=`echo $offset_string`
			;;
		"HE_20")
			findMinDelayChannel "${all_channels_6g_20[@]}"
			formatDelay $min_delay
			findOffsetValues $base_k $offset_16bit
			echo "Mode:$mode, Base Channel:$base_chan, Base K:$base_k, Offsets:$offset_string"

			base_chan_6g_20=$base_chan
			base_k_6g_20=$base_k

			i=0
			lower_20_chan=30
			first_entry_lower=1
			first_entry_higher=1
			for ((i=1; i<=${#all_channels_6g_20[@]}; i++))
			do
				offset_value=`echo $offset_string | cut -d"," -f$i`

				if [ $i -le $lower_20_chan ]; then
					if [ $first_entry_lower -eq 1 ]; then
						offsets_k_6g_20_l=`echo $offset_value`
					else
						offsets_k_6g_20_l=`echo $offsets_k_6g_20_l,$offset_value`
					fi
					first_entry_lower=0
				fi

				if [ $i -gt $lower_20_chan ]; then
					if [ $first_entry_higher -eq 1 ]; then
						offsets_k_6g_20_h=`echo $offset_value`
					else
						offsets_k_6g_20_h=`echo $offsets_k_6g_20_h,$offset_value`
					fi
					first_entry_higher=0
				fi
			done
			;;
	esac
done
#-------------------------------------------------------------------------------------------------#
echo "# Kvalues for PHYTS method, in ps resolution" >> $out_file
echo "phyts_he6g160_kval=${phyts_he6g160_kval}" >> $out_file
echo "phyts_he6g80_kval=${phyts_he6g80_kval}" >> $out_file
echo "phyts_he6g40_kval=${phyts_he6g40_kval}" >> $out_file
echo "phyts_he6g20_kval=${phyts_he6g20_kval}" >> $out_file
echo "# Base K Values (For the HE case 6G 160/80/40/20)" >> $out_file
echo "proxd_basekval_6g=$base_k_6g_160,$base_k_6g_80,$base_k_6g_40,$base_k_6g_20" >> $out_file
echo "# Offsets across channels" >> $out_file
echo "proxd_6g_160mkval=$offsets_k_6g_160" >> $out_file
echo "proxd_6g_80mkval=$offsets_k_6g_80" >> $out_file
echo "proxd_6g_40mkval=$offsets_k_6g_40" >> $out_file
echo "proxd_6g_low_20mkval=$offsets_k_6g_20_l" >> $out_file
echo "proxd_6g_high_20mkval=$offsets_k_6g_20_h" >> $out_file

he6g20kvals=$( echo ${phyts_he6g20_kval} | sed 's/,/ /g' )
he6g40kvals=$( echo ${phyts_he6g40_kval} | sed 's/,/ /g' )
he6g80kvals=$( echo ${phyts_he6g80_kval} | sed 's/,/ /g' )
he6g160kvals=$( echo ${phyts_he6g160_kval} | sed 's/,/ /g' )

idx=0
for kval in ${he6g20kvals[@]}
do
	echo "${all_channels_6g_20[$idx]}	$kval" >> "${out_file_pfx}_bw20.txt"
	idx=`expr $idx + 1`
done

idx=0
for kval in ${he6g40kvals[@]}
do
	echo "${all_channels_6g_40[$idx]}	$kval" >> "${out_file_pfx}_bw40.txt"
	idx=`expr $idx + 1`
done

idx=0
for kval in ${he6g80kvals[@]}
do
	echo "${all_channels_6g_80[$idx]}	$kval" >> "${out_file_pfx}_bw80.txt"
	idx=`expr $idx + 1`
done

idx=0
for kval in ${he6g160kvals[@]}
do
	echo "${all_channels_6g_160[$idx]}	$kval" >> "${out_file_pfx}_bw160.txt"
	idx=`expr $idx + 1`
done

end=`date +%s`
runtime=$((end-start))
echo "Runtime(Hrs:Mins:Secs)=$(date -d@${runtime} -u +%H:%M:%S)"
