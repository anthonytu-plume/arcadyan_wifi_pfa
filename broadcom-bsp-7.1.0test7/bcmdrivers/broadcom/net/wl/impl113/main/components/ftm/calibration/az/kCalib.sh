#!/bin/bash
###################################################################
# Script Name   : kCalib.sh <Exec "sh kCalib.sh" for more info>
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
# $Id: kCalib.sh 879318 2026-09-18 20:17:53Z $
###################################################################

# sh kCalib.sh <init_ip> <resp_ip> <actual_distance_between_devices_in_m>
if [ $# -ne 5 ]; then
	echo
	echo "Usage  : ./kCalib.sh <init_IP> <resp_IP> <Actual Distance b/w devices in m> <type: mc/az> <no_loop>"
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

no_loop=$5 # for calibration, use 100; use smaller values for debug

#-------------------------------------------------------------------------------------------------#
# Generate delay-values for the following cases, one after another
#-------------------------------------------------------------------------------------------------#
he_modes_phyts=( "HE_160" "HE_80" "HE_40" "HE_20" "HE_2G20" "HE_2G40" )
#he_modes_phyts=( "HE_160" "HE_80" "HE_40" "HE_20")

#he_modes_phyts=( "HE_20" )
#he_modes_phyts=( "HE_160" )
#he_modes_phyts=( "HE_2G40" )
#he_modes_phyts=( "HE_2G20" )
#he_modes_phyts=( "HE_2G20" "HE_2G40" )
#he_modes_phyts=()
vht_modes_phyts=( "VHT_160" "VHT_80" "VHT_40" "VHT_20" "VHT_2G20" )
#vht_modes_phyts=( "VHT_2G20" )
#vht_modes_phyts=()
all_modes_phyts=(
		"${he_modes_phyts[@]}"
		#"${vht_modes_phyts[@]}"
	)
###################################
#  uncomment below to test avb method
#  comment below to skip testing avb method and focus on phyts method
#vht_modes=( "VHT_160" "VHT_80" "VHT_40" "VHT_20" "VHT_2G20" )
#legacy_modes_6=( "LEG6_160" "LEG6_80" "LEG6_40" "LEG6_20" "LEG6_2G20" )
#legacy_modes_non_6=( "LEGNON6_160" "LEGNON6_80" "LEGNON6_40" "LEGNON6_20" "LEGNON6_2G20" )
#ht_modes_mcs0=( "HTM0_40" "HTM0_20" "HTM0_2G20" )
#ht_modes_non_mcs0=( "HTNONM0_40" "HTNONM0_20" "HTNONM0_2G20" )
#non_vht_modes=(
#		"${legacy_modes_6[@]}"
#		"${legacy_modes_non_6[@]}"
#		"${ht_modes_mcs0[@]}"
#		"${ht_modes_non_mcs0[@]}"
#		)
#
#vht_subband_modes=( "VHT_80IN160" "VHT_40IN160" "VHT_20IN160"
#			"VHT_40IN80" "VHT_20IN80" "VHT_20IN40" )
#legacy_modes_6_subband_modes=( "LEG6_80IN160" "LEG6_40IN160" "LEG6_20IN160"
#			 "LEG6_40IN80" "LEG6_20IN80" "LEG6_20IN40" )
#legacy_modes_non_6_subband_modes=( "LEGNON6_80IN160" "LEGNON6_40IN160" "LEGNON6_20IN160"
#			 "LEGNON6_40IN80" "LEGNON6_20IN80" "LEGNON6_20IN40" )
#ht_modes_mcs0_subband_modes=( "HTM0_20IN40" )
#ht_modes_non_mcs0_subband_modes=( "HTNONM0_20IN40" )
#
#non_vht_subband_modes=(
#		"${legacy_modes_6_subband_modes[@]}"
#		"${legacy_modes_non_6_subband_modes[@]}"
#		"${ht_modes_mcs0_subband_modes[@]}"
#		"${ht_modes_non_mcs0_subband_modes[@]}"
#		)
#all_subband_modes=(
#		"${vht_subband_modes[@]}"
#		"${non_vht_subband_modes[@]}"
#	)

##################
vht_modes=()
legacy_modes_6=()
legacy_modes_non_6=()
ht_modes_mcs0=()
ht_modes_non_mcs0=()
non_vht_modes=()
vht_subband_modes=()
legacy_modes_6_subband_modes=()
legacy_modes_non_6_subband_modes=()
ht_modes_mcs0_subband_modes=()
ht_modes_non_mcs0_subband_modes=()
non_vht_subband_modes=()
all_subband_modes=()
#####################################
all_modes=(
		"${vht_modes[@]}"
		"${non_vht_modes[@]}"
		"${all_subband_modes[@]}"
	)

echo "All Modes PHYTS: ${all_modes_phyts[@]}"
echo "All Modes: ${all_modes[@]}"
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# NVRAM Parameters offset positioning, using first 20MHz primary band
#-------------------------------------------------------------------------------------------------#
all_channels_5g_160=( "36/160" "100/160" "149/160" )
all_channels_5g_80=( "36/80" "52/80"  "100/80" "116/80" "132/80" "149/80" "165/80" )
#all_channels_5g_80=( "149/80" )
all_channels_5g_40=( "36/40" "44/40" "52/40" "60/40" "100/40" "108/40" "116/40" "124/40" "132/40"
						"140/40" "149/40" "157/40" "165/40" "173/40" )
all_channels_5g_20=( "36/20" "40/20" "44/20" "48/20" "52/20" "56/20" "60/20" "64/20"
		"100/20" "104/20" "108/20" "112/20" "116/20" "120/20" "124/20" "128/20" "132/20" "136/20" "140/20" "144/20"
		"149/20" "153/20" "157/20" "161/20" "165/20" "169/20" "173/20" "177/20" )
all_channels_2g_20=( "1" "2" "3" "4" "5" "6" "7" "8" "9" "10" "11" "12" "13" "14" )
all_channels_2g_40=( "1l" "2l" "3l" "4l" "5l" "6l" "11u" "12u" "13u" )
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Main flow
#-------------------------------------------------------------------------------------------------#
main () {
	res_file="res_delay_value.txt"
	out_file="logs/nvram_params.txt"
	rm -f $out_file

	echo "Re-Init devices"
	reInitDevice $r_id
	reInitDevice $i_id
	#---------------------------------------------------------------------------------------------#
	# Find total delay for supported VHT modes, across all the channels
	#---------------------------------------------------------------------------------------------#
	echo "Re-Init devices done!..."
	if [[ $typ == "ntb" ]]; then
		avb=0 # Tune for PHYTS method
		he=1 # Tune for PHYTS method
		for mode in ${he_modes_phyts[@]}
		do
		       # Don't change main directory (use "logs")
		       folder="logs/"$mode"_"$avb
		       setConfig $mode
		       echo "Config: $bwConfig $frameConfig avb:$avb type:$typ"
		       echo "invoking ./TriggerRanging.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $he $typ"
		       ./TriggerRanging.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $he $typ

			# Compute K-values from the delays for all the modes and channels
			parseResults $folder $res_file
			getAllChanList $bwConfig

			echo "All Chan list : ${all_chan_list[@]}"
			findDelayValues ${all_chan_list[@]}
			case $bwConfig in
				"160")
					phyts_he5g160_kval=${offset_string[@]}
					;;
				"80")
					phyts_he5g80_kval=${offset_string[@]}
					;;
				"40")
					phyts_he5g40_kval=${offset_string[@]}
					;;
				"20")
					phyts_he5g20_kval=${offset_string[@]}
					;;
				"2G20")
					phyts_he2g20_kval=${offset_string[@]}
					;;
				"2G40")
					phyts_he2g40_kval=${offset_string[@]}
					;;
			esac

		done

		nvram_params=(
			"# Kvalues for PHYTS method, in ps resolution"
			"phyts_he5g160_kval=${phyts_he5g160_kval}"
			"phyts_he5g80_kval=${phyts_he5g80_kval}"
			"phyts_he5g40_kval=${phyts_he5g40_kval}"
			"phyts_he5g20_kval=${phyts_he5g20_kval}"
			"phyts_he2g20_kval=${phyts_he2g20_kval}"
			"phyts_he2g40_kval=${phyts_he2g40_kval}"
			)

		for ((index=0;index<${#nvram_params[@]};index++))
		do
			echo "${nvram_params[$index]}" >> $out_file
		done

	elif [[ $typ == "mc" ]]; then
		avb=0 # Tune for PHYTS method
		he=1 # Tune for PHYTS method
		for mode in ${he_modes_phyts[@]}
		do
			# Don't change main directory (use "logs")
			folder="logs/"$mode"_"$avb
			setConfig $mode
			echo "Config: $bwConfig $frameConfig avb:$avb type:$typ"
			echo "invoking ./TriggerRanging.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $he $typ"
			./TriggerRanging.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $he $typ

			# Compute K-values from the delays for all the modes and channels
			parseResults $folder $res_file
			getAllChanList $bwConfig

			findDelayValues ${all_chan_list[@]}
			case $bwConfig in
				"160")
					phyts_he5g160_kval=${offset_string[@]}
					;;
				"80")
					phyts_he5g80_kval=${offset_string[@]}
					;;
				"40")
					phyts_he5g40_kval=${offset_string[@]}
					;;
				"20")
					phyts_he5g20_kval=${offset_string[@]}
					;;
				"2G20")
					phyts_he2g20_kval=${offset_string[@]}
					;;
			esac

		done

		avb=0 # Tune for PHYTS method
		he=0 # Tune for PHYTS method
		for mode in ${vht_modes_phyts[@]}
		do
			# Don't change main directory (use "logs")
			folder="logs/"$mode"_"$avb
			setConfig $mode
			echo "Config: $bwConfig $frameConfig avb:$avb type:$typ"
			echo "invoking ./TriggerRanging.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $he $typ"
			./TriggerRanging.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $he $typ

			# Compute K-values from the delays for all the modes and channels
			parseResults $folder $res_file
			getAllChanList $bwConfig

			findDelayValues ${all_chan_list[@]}
			case $bwConfig in
				"160")
					phyts_5g160_kval=${offset_string[@]}
					;;
				"80")
					phyts_5g80_kval=${offset_string[@]}
					;;
				"40")
					phyts_5g40_kval=${offset_string[@]}
					;;
				"20")
					phyts_5g20_kval=${offset_string[@]}
					;;
				"2G20")
					phyts_2g20_kval=${offset_string[@]}
					;;
			esac

		done

		#---------------------------------------------------------------------------------------------#
		bw_index=0
		avb=1 # Tune for AVB method
		#---------------------------------------------------------------------------------------------#
		# Find total delay for all the VHT modes, across all the channels, except for sub-bands
		#---------------------------------------------------------------------------------------------#
		for mode in ${vht_modes[@]}
		do
			# Don't change main directory (use "logs")
			folder="logs/$mode"
			setConfig $mode
			echo "Config: $bwConfig $frameConfig avb:$avb type:$typ"
			# Run for all combination for that particular mode, and generate k values
			echo "invoking ./TriggerRanging.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $he $typ"
			./TriggerRanging.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $he $typ

			# Compute K-values from the delays for all the VHT modes and channels, also store the base channels
			# for each case
			parseResults $folder $res_file

			getAllChanList $bwConfig

			# Find minimum delay across all channels and offsets from it accordingly
			findMinDelayChannel "${all_chan_list[@]}"
			formatDelay $min_delay
			if [ $bwConfig = "2G20" ]; then
				off_16bit=0
			else
				off_16bit=0
			fi
			findOffsetValues $base_k $off_16bit

			echo "Mode:$mode, Base Channel:$base_chan, Base K:$base_k, Offsets:$offset_string"

			base_channel[$bw_index]=$base_chan
			base_k_val[$bw_index]=$base_k
			base_offsets_k_val[$bw_index]=$offset_string
			total_base_k_val[$bw_index]=$total_base_k
			bw_index=$(($bw_index+1))
		done

		# Base channel list for other frame formats
		# Channel list order: [0:160MHz 1:80MHz 2:40MHz 3:20MHz 4:2G20MHz]
		rm -rf logs/base_channels.txt
		for bw_index in {0..4}; do
			printf "${base_channel[$bw_index]}\n" >> logs/base_channels.txt
		done

		#---------------------------------------------------------------------------------------------#
		# Find total delay for all the non-VHT modes, on only base channels
		#---------------------------------------------------------------------------------------------#
		leg6_bw_index=0
		legnon6_bw_index=0
		htm0_bw_index=2	# As 160MHz, 80Mhz HT packets are not supported by standard
		htnonm0_bw_index=2
		for mode in ${non_vht_modes[@]}; do
			folder="logs/$mode"
			setConfig $mode
			echo "Config: $bwConfig $frameConfig avb:$avb type:$typ"
			# Run for all combination for that particular mode, and generate k values
			echo "invoking ./TriggerRanging.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $he $typ"
			./TriggerRanging.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $he $typ

			# Compute K-values from the delays for all the non-VHT modes on base channels
			parseResults $folder $res_file

			getAllChanList $bwConfig
			# Find minimum delay for base_channel
			findMinDelayChannel "${all_chan_list[@]}"
			# As FTM is VHT and ACK is LEG, subtract VHT FTM base_k to get the Legacy base k value
			if [ $frameConfig = "LEG6" ]; then
				leg6_base_k_val[$leg6_bw_index]=`expr $min_delay - ${total_base_k_val[$leg6_bw_index]}`
				leg6_offsets_k_val[$leg6_bw_index]=`expr ${total_base_k_val[$leg6_bw_index]} - ${leg6_base_k_val[$leg6_bw_index]}`
				echo "Mode:$mode, Base K:(${leg6_base_k_val[$leg6_bw_index]}), Offset:(${leg6_offsets_k_val[$leg6_bw_index]})"
				leg6_bw_index=$(($leg6_bw_index+1))
			fi
			if [ $frameConfig = "LEGNON6" ]; then
				legnon6_base_k_val[$legnon6_bw_index]=`expr $min_delay - ${total_base_k_val[$legnon6_bw_index]}`
				legnon6_offsets_k_val[$legnon6_bw_index]=`expr ${total_base_k_val[$legnon6_bw_index]} - ${legnon6_base_k_val[$legnon6_bw_index]}`
				echo "Mode:$mode, Base K:(${legnon6_base_k_val[$legnon6_bw_index]}), Offset:(${legnon6_offsets_k_val[$legnon6_bw_index]})"
				legnon6_bw_index=$(($legnon6_bw_index+1))
			fi
			# For HT case, FTM is HT packet where as ACK is legacy packet
			if [ $frameConfig = "HTM0" ]; then
				htm0_base_k_val[$htm0_bw_index]=`expr $min_delay - ${leg6_base_k_val[$htm0_bw_index]}`
				htm0_offsets_k_val[$htm0_bw_index]=`expr ${total_base_k_val[$htm0_bw_index]} - ${htm0_base_k_val[$htm0_bw_index]}`
				echo "Mode:$mode, Base K:(${htm0_base_k_val[$htm0_bw_index]}), Offset:(${htm0_offsets_k_val[$htm0_bw_index]})"
				htm0_bw_index=$(($htm0_bw_index+1))
			fi
			if [ $frameConfig = "HTNONM0" ]; then
				htnonm0_base_k_val[$htnonm0_bw_index]=`expr $min_delay - ${legnon6_base_k_val[$htnonm0_bw_index]}`
				htnonm0_offsets_k_val[$htnonm0_bw_index]=`expr ${total_base_k_val[$htnonm0_bw_index]} - ${htnonm0_base_k_val[$htnonm0_bw_index]}`
				echo "Mode:$mode, Base K:(${htnonm0_base_k_val[$htnonm0_bw_index]}), Offset:(${htnonm0_offsets_k_val[$htnonm0_bw_index]})"
				htnonm0_bw_index=$(($htnonm0_bw_index+1))
			fi

		done

		#---------------------------------------------------------------------------------------------#
		# Find total delay for all the subband modes, on only base channels
		#---------------------------------------------------------------------------------------------#
		vht_subidx=0
		leg6_subidx=0
		legnon6_subidx=0
		for mode in ${all_subband_modes[@]}
		do
			folder="logs/$mode"
			setConfig $mode
			echo $bwConfig $frameConfig

			# Run for all combination for that particular mode, and generate k values
			echo "invoking ./TriggerRanging.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $he $typ"
			./TriggerRanging.sh $i_id $r_id $actual_dist $bwConfig $frameConfig $folder $res_file $no_loop $avb $he $typ

			# Compute K-values from the delays for all the sub-band modes on base channels
			parseResults $folder $res_file

			radio_bw=`echo $bwConfig | cut -d"N" -f2`
			getAllChanList $radio_bw
			findMinDelayChannel "${all_chan_list[@]}"

			case $radio_bw in
				"160")
					base_k_idx=0
					;;
				"80")
					base_k_idx=1
					;;
				"40")
					base_k_idx=2
					;;
			esac

			if [ $frameConfig = "VHT" ]; then
				formatDelay $min_delay
				base_k_vht_subband[$vht_subidx]=$base_k
				vht_subband_offset[$vht_subidx]=`expr ${base_k_val[$base_k_idx]} - ${base_k_vht_subband[$vht_subidx]}`
				echo "Mode:$mode, Base K:${base_k_vht_subband[$vht_subidx]}, Subband offset: ${vht_subband_offset[$vht_subidx]}"
				vht_subidx=$(($vht_subidx+1))
			elif [ $frameConfig = "LEG6" ]; then
				base_k_leg6_subband[$leg6_subidx]=`expr $min_delay - ${base_k_vht_subband[$leg6_subidx]}`
				leg6_subband_offset[$leg6_subidx]=`expr ${leg6_base_k_val[$base_k_idx]} - ${base_k_leg6_subband[$leg6_subidx]}`
				echo "Mode:$mode, Base K:${base_k_leg6_subband[$leg6_subidx]}, Subband offset: ${leg6_subband_offset[$leg6_subidx]}"
				leg6_subidx=$(($leg6_subidx+1))
			elif [ $frameConfig = "LEGNON6" ]; then
				base_k_legnon6_subband[$legnon6_subidx]=`expr $min_delay - ${base_k_vht_subband[$legnon6_subidx]}`
				legnon6_subband_offset[$legnon6_subidx]=`expr ${legnon6_base_k_val[$base_k_idx]} - ${base_k_legnon6_subband[$legnon6_subidx]}`
				echo "Mode:$mode, Base K:${base_k_legnon6_subband[$legnon6_subidx]}, Subband offset: ${legnon6_subband_offset[$legnon6_subidx]}"
				legnon6_subidx=$(($legnon6_subidx+1))
			elif [ $frameConfig = "HTM0" ]; then
				# Only 20IN40 is supported
				base_k_htm0_subband=`expr $min_delay - ${base_k_leg6_subband[5]}`
				htm0_subband_offset=`expr ${htm0_base_k_val[$base_k_idx]} - $base_k_htm0_subband`
				echo "Mode:$mode, Base K:${base_k_htm0_subband}, Subband offset: ${htm0_subband_offset}"
			elif [ $frameConfig = "HTNONM0" ]; then
				base_k_htnonm0_subband=`expr $min_delay - ${base_k_legnon6_subband[5]}`
				htnonm0_subband_offset=`expr ${htnonm0_base_k_val[$base_k_idx]} - $base_k_htnonm0_subband`
				echo "Mode:$mode, Base K:${base_k_htnonm0_subband}, Subband offset: ${htnonm0_subband_offset}"
			else
				echo "Unsupported frame format"
				exit
			fi

		done

		nvram_params=(
			"# Kvalues for PHYTS method, in ps resolution"
			"phyts_he5g160_kval=${phyts_he5g160_kval}"
			"phyts_he5g80_kval=${phyts_he5g80_kval}"
			"phyts_he5g40_kval=${phyts_he5g40_kval}"
			"phyts_he5g20_kval=${phyts_he5g20_kval}"
			"phyts_he2g20_kval=${phyts_he2g20_kval}"
			"phyts_vht5g160_kval=${phyts_5g160_kval}"
			"phyts_vht5g80_kval=${phyts_5g80_kval}"
			"phyts_vht5g40_kval=${phyts_5g40_kval}"
			"phyts_vht5g20_kval=${phyts_5g20_kval}"
			"phyts_vht2g20_kval=${phyts_2g20_kval}"
			"# Base K Values (For the VHT case 5G 160 & 5G80/40/20/2G20)"
			"proxd_basekival_5g_160=${base_k_val[0]}"
			"proxd_basektval_5g_160=${base_k_val[0]}"
			"proxd_basekival=${base_k_val[1]},${base_k_val[2]},${base_k_val[3]},${base_k_val[4]}"
			"proxd_basektval=${base_k_val[1]},${base_k_val[2]},${base_k_val[3]},${base_k_val[4]}"
			"# Offsets across channels (Upper nibble for target, lower nibble for initiator - saved in hex)"
			"proxd_160mkval=${base_offsets_k_val[0]}"
			"proxd_80mkval=${base_offsets_k_val[1]}"
			"proxd_40mkval=${base_offsets_k_val[2]}"
			"proxd_20mkval=${base_offsets_k_val[3]}"
			"proxd_2gkval=${base_offsets_k_val[4]}"
			"# Offsets across frame formats @ Initiator"
			"# Only for non-VHT frame (Leg6, Leg non-6, mcs0, non-mcs0)"
			"# Delta between the base values are adjusted here"
			"proxdi_rate160m=${leg6_offsets_k_val[0]},${legnon6_offsets_k_val[0]},0,0"
			"proxdi_rate80m=${leg6_offsets_k_val[1]},${legnon6_offsets_k_val[1]},0,0"
			"proxdi_rate40m=${leg6_offsets_k_val[2]},${legnon6_offsets_k_val[2]},${htm0_offsets_k_val[2]},${htnonm0_offsets_k_val[2]}"
			"proxdi_rate20m=${leg6_offsets_k_val[3]},${legnon6_offsets_k_val[3]},${htm0_offsets_k_val[3]},${htnonm0_offsets_k_val[3]}"
			"proxdi_rate2g=${leg6_offsets_k_val[4]},${legnon6_offsets_k_val[4]},${htm0_offsets_k_val[4]},${htnonm0_offsets_k_val[4]}"
			"proxdi_ack=0,0,0,0"
			"# Offsets across frame formats @ Responder"
			"proxdt_rate160m=${leg6_offsets_k_val[0]},${legnon6_offsets_k_val[0]},0,0"
			"proxdt_rate80m=${leg6_offsets_k_val[1]},${legnon6_offsets_k_val[1]},0,0"
			"proxdt_rate40m=${leg6_offsets_k_val[2]},${legnon6_offsets_k_val[2]},${htm0_offsets_k_val[2]},${htnonm0_offsets_k_val[2]}"
			"proxdt_rate20m=${leg6_offsets_k_val[3]},${legnon6_offsets_k_val[3]},${htm0_offsets_k_val[3]},${htnonm0_offsets_k_val[3]}"
			"proxdt_rate2g=${leg6_offsets_k_val[4]},${legnon6_offsets_k_val[4]},${htm0_offsets_k_val[4]},${htnonm0_offsets_k_val[4]}"
			"proxdt_ack=0,0,0,0"
			"# Offsets for sub-bands (VHT, Leg6, Leg non-6, mcs0, non-mcs0)"
			"proxd_sub160m80m=${vht_subband_offset[0]},${leg6_subband_offset[0]},${legnon6_subband_offset[0]},0,0"
			"proxd_sub160m40m=${vht_subband_offset[1]},${leg6_subband_offset[1]},${legnon6_subband_offset[1]},0,0"
			"proxd_sub160m20m=${vht_subband_offset[2]},${leg6_subband_offset[2]},${legnon6_subband_offset[2]},0,0"
			"proxd_sub80m40m=${vht_subband_offset[3]},${leg6_subband_offset[3]},${legnon6_subband_offset[3]},0,0"
			"proxd_sub80m20m=${vht_subband_offset[4]},${leg6_subband_offset[4]},${legnon6_subband_offset[4]},0,0"
			"proxd_sub40m20m=${vht_subband_offset[5]},${leg6_subband_offset[5]},${legnon6_subband_offset[5]},$htm0_subband_offset,$htnonm0_subband_offset"
			)

		for ((index=0;index<${#nvram_params[@]};index++))
		do
			echo "${nvram_params[$index]}" >> $out_file
		done

	fi

	end=`date +%s`
	runtime=$((end-start))
	echo "Runtime(hrs:mins:secs)=$(date -d@${runtime} -u +%H:%M:%S)"
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Other function definitions
#-------------------------------------------------------------------------------------------------#
# Get all the channel for bw_mode, arg: {bw_mode}
getAllChanList () {
	bw_mode=$1
	case $bw_mode in
		"160")
			all_chan_list=(${all_channels_5g_160[@]})
			;;
		"80")
			all_chan_list=(${all_channels_5g_80[@]})
			;;
		"40")
			all_chan_list=(${all_channels_5g_40[@]})
			;;
		"20")
			all_chan_list=(${all_channels_5g_20[@]})
			;;
		"2G20")
			all_chan_list=(${all_channels_2g_20[@]})
			;;
		"2G40")
			all_chan_list=(${all_channels_2g_40[@]})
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
	total_base_k=$base_k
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
				if [[ $typ == "ntb" ]]; then
					offsets[$index]=`printf '0x%0.4x%0.4x' $dec $dec`
				else
					offsets[$index]=`printf '0x%0.4x%0.4x' $dec $dec`
				fi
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
			offset_string=`echo $offset_string, $offset`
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
	mkdir -p logs
	adb -s $1 shell wl ver >> logs/wlver.txt
	adb -s $1 shell wl -i wl0 revinfo >> logs/wlrevinfo0.txt
	adb -s $1 shell wl -i wl1 revinfo >> logs/wlrevinfo1.txt
	adb -s $1 shell wl -i wl2 revinfo >> logs/wlrevinfo2.txt
	adb -s $1 shell dmesg -n 1
# down all radios on the AP; only the radio under test will be set up
	adb -s $1 shell es -i wl0 mode 0
	adb -s $1 shell es -i wl1 mode 0
	adb -s $1 shell es -i wl2 mode 0
# down any other AP radios in the test area
#	adb -s 192.168.1.1 shell wl -i wl0 down
#	adb -s 192.168.1.1 shell wl -i wl1 down
#	adb -s 192.168.1.1 shell wl -i wl2 down
}
#-------------------------------------------------------------------------------------------------#

#-------------------------------------------------------------------------------------------------#
# Execute main loop
main $@; exit
#-------------------------------------------------------------------------------------------------#
