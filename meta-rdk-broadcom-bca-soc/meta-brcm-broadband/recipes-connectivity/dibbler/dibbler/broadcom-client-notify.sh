#!/bin/bash

# author: Vladimir Samokhin
#  Special Broadcom script to process incoming PKTCBL DHCPv6 options

source /etc/utopia/service.d/log_env_var.sh
source /etc/utopia/service.d/log_capture_path.sh
LOGFILE=/var/lib/dibbler/brcm-client.sh-log

UDHCP6C_DIR=/tmp/udhcp6c/$IFACE
OPTION17_FILE=$UDHCP6C_DIR/option17.out
OPTION24_FILE=$UDHCP6C_DIR/option24.out
OPTION39_FILE=$UDHCP6C_DIR/option39.out

set >> $LOGFILE
RESOLV_CONF="/etc/resolv.conf"
RESOLV_CONF_TMP="/tmp/resolv_tmp.conf"
SYSEVENT_CLEAR_TMP="/tmp/sysevent_clear_tmp.txt"
R=""

mta_dhcp_option_received=0
echo "Broadcom option 17, 24, 39 dibbler script start, files $OPTION24_FILE, $OPTION39_FILE=" >> $LOGFILE
mkdir /tmp/udhcp6c
mkdir $UDHCP6C_DIR

RESOLV_CONF_override_needed=0

suboption=""
suboption_data=""
opt_17_empty=1
opt_17_header=0
opt_17_len=0
opt_17_subopt_1_len=0
opt_17_subopt_32_len=0
opt_17_subopt_33_len=0
opt_17_subopt_34_len=0
opt_17_subopt_37_len=0
opt_17_subopt_38_len=0
opt_17_subopt_2171_len=0

# The code below receives DHCP options, and if necessary, parses sub-options 
#  stores them all into temporary files for voice application to read
# At this point, PKTCBL voice application is interested in Option 17 (with suboptions), 24 and 39
if [ "$SRV_OPTION17" != "" ]; then

  # echo "NEW OPTION17 FILE" >> $OPTION17_FILE_NEW
  if [ $opt_17_empty != 0 ]; then
     opt_17_empty=0
     # Initial option 17 length (8 bytes) - option ID, overall length, enterprise ID
     opt_17_len=8
  fi
  echo "Option 17 $SRV_OPTION17" >> $LOGFILE
  for j in $SRV_OPTION17; do
    suboption=`echo $j | cut -d = -f 1`
    suboption_data=`echo $j | cut -d = -f 2`
    case "$suboption" in
        "vendor")
        echo "Suboption vendor-id is $suboption_data in option 17" >> $LOGFILE
        ;;
        "1")
        echo "Suboption 1 $suboption_data in option 17" >> $LOGFILE
        # echo "1 $suboption_data" >> $OPTION17_FILE
        if [[ $suboption_data == *:* ]];then
            IFS=':'
        else
            IFS=' '
        fi
        read -ra opt_17_subopt_1_data_array <<< "$suboption_data"
        opt_17_subopt_1_len=${#opt_17_subopt_1_data_array[@]}
        opt_17_len=$((opt_17_len+opt_17_subopt_1_len+4))
        ;;
        "32")
        echo "Suboption 32 $suboption_data in option 17" >> $LOGFILE
        # echo "32 $suboption_data" >> $OPTION17_FILE
        if [[ $suboption_data == *:* ]];then
            IFS=':'
        else
            IFS=' '
        fi
        read -ra opt_17_subopt_32_data_array <<< "$suboption_data"
        opt_17_subopt_32_len=${#opt_17_subopt_32_data_array[@]}
        opt_17_len=$((opt_17_len+opt_17_subopt_32_len+4))
        ;;
        "33")
        echo "Suboption 33 $suboption_data in option 17" >> $LOGFILE
        # echo "33 $suboption_data" >> $OPTION17_FILE
        if [[ $suboption_data == *:* ]];then
            IFS=':'
        else
            IFS=' '
        fi
        read -ra opt_17_subopt_33_data_array <<< "$suboption_data"
        opt_17_subopt_33_len=${#opt_17_subopt_33_data_array[@]}
        opt_17_len=$((opt_17_len+opt_17_subopt_33_len+4))
        ;;
        "34")
        echo "Suboption 34 $suboption_data in option 17" >> $LOGFILE
        # echo "34 $suboption_data" >> $OPTION17_FILE
        if [[ $suboption_data == *:* ]];then
            IFS=':'
        else
            IFS=' '
        fi
        read -ra opt_17_subopt_34_data_array <<< "$suboption_data"
        opt_17_subopt_34_len=${#opt_17_subopt_34_data_array[@]}
        opt_17_len=$((opt_17_len+opt_17_subopt_34_len+4))
        ;;
        "37")
        echo "Suboption 37 $suboption_data in option 17" >> $LOGFILE
        # echo "37 $suboption_data" >> $OPTION17_FILE
        if [[ $suboption_data == *:* ]];then
            IFS=':'
        else
            IFS=' '
        fi
        read -ra opt_17_subopt_37_data_array <<< "$suboption_data"
        opt_17_subopt_37_len=${#opt_17_subopt_37_data_array[@]}
        opt_17_len=$((opt_17_len+opt_17_subopt_37_len+4))
        ;;
        "38")
        echo "Suboption 38 $suboption_data in option 17" >> $LOGFILE
        # echo "38 $suboption_data" >> $OPTION17_FILE
        if [[ $suboption_data == *:* ]];then
            IFS=':'
        else
            IFS=' '
        fi
        read -ra opt_17_subopt_38_data_array <<< "$suboption_data"
        opt_17_subopt_38_len=${#opt_17_subopt_38_data_array[@]}
        opt_17_len=$((opt_17_len+opt_17_subopt_38_len+4))
        ;;
        "2171")
        echo "Suboption List is $suboption_data in option 17" >> $LOGFILE 
        # echo "2171 $suboption_data" >> $OPTION17_FILE
        if [[ $suboption_data == *:* ]];then
            IFS=':'
        else
            IFS=' '
        fi
        read -ra opt_17_subopt_2171_data_array <<< "$suboption_data"
        opt_17_subopt_2171_len=${#opt_17_subopt_2171_data_array[@]}
        opt_17_len=$((opt_17_len+opt_17_subopt_2171_len+4))
     esac
  done

  if [ $opt_17_empty != 1 ];then
     if [ $opt_17_header != 1 ];then
        opt_17_len_hex=$(printf "%x" "$((opt_17_len))")
        # At this point we have looped through all suboptions and have the overall option 17 length
        # Form the header of option 17, using its type, overall length and enterprise ID (0x11 0x8b) in hex form
        echo -en \\x0\\x11\\x0\\x$opt_17_len_hex\\x0\\x0\\x11\\x8b >> $OPTION17_FILE
        # header is formed only once
        opt_17_header=1
     fi
     if [ $opt_17_subopt_1_len != 0 ];then
        # Add sub-option 1
        opt_17_subopt_1_len_hex=$(printf "%x" "$((opt_17_subopt_1_len))")
        echo -en \\x0\\x1\\x0\\x$opt_17_subopt_1_len_hex >> $OPTION17_FILE
        for item in "${opt_17_subopt_1_data_array[@]}";
        do
           # IPv6 address in hex form
           echo -en \\x$item >> $OPTION17_FILE
        done
     fi
     if [ $opt_17_subopt_32_len != 0 ];then
        # Add sub-option 32
        opt_17_subopt_32_len_hex=$(printf "%x" "$((opt_17_subopt_32_len))")
        echo -en \\x0\\x20\\x0\\x$opt_17_subopt_32_len_hex >> $OPTION17_FILE
        for item in "${opt_17_subopt_32_data_array[@]}";
        do
           # IPv6 address in hex form
           echo -en \\x$item >> $OPTION17_FILE
        done
     fi
     if [ $opt_17_subopt_33_len != 0 ];then
        # Add sub-option 33
        opt_17_subopt_33_len_hex=$(printf "%x" "$((opt_17_subopt_33_len))")
        echo -en \\x0\\x21\\x0\\x$opt_17_subopt_33_len_hex >> $OPTION17_FILE
        for item in "${opt_17_subopt_33_data_array[@]}";
        do
           # BIN filename (text, in hex form)
           echo -en \\x$item >> $OPTION17_FILE
        done
     fi
     if [ $opt_17_subopt_34_len != 0 ];then
        # Add sub-option 34
        opt_17_subopt_34_len_hex=$(printf "%x" "$((opt_17_subopt_34_len))")
        echo -en \\x0\\x22\\x0\\x$opt_17_subopt_34_len_hex >> $OPTION17_FILE
        for item in "${opt_17_subopt_34_data_array[@]}";
        do
           # IPv6 address in hex form
           echo -en \\x$item >> $OPTION17_FILE
        done
     fi
     if [ $opt_17_subopt_37_len != 0 ];then
        # Add sub-option 37
        opt_17_subopt_37_len_hex=$(printf "%x" "$((opt_17_subopt_37_len))")
        echo -en \\x0\\x25\\x0\\x$opt_17_subopt_37_len_hex >> $OPTION17_FILE
        for item in "${opt_17_subopt_37_data_array[@]}";
        do
           # IPv6 address in hex form
           echo -en \\x$item >> $OPTION17_FILE
        done
     fi
     if [ $opt_17_subopt_38_len != 0 ];then
        # Add sub-option 38
        opt_17_subopt_38_len_hex=$(printf "%x" "$((opt_17_subopt_38_len))")
        echo -en \\x0\\x26\\x0\\x$opt_17_subopt_38_len_hex >> $OPTION17_FILE
        for item in "${opt_17_subopt_38_data_array[@]}";
        do
           echo -en \\x$item >> $OPTION17_FILE
        done
     fi
     if [ $opt_17_subopt_2171_len != 0 ];then
        # Add sub-option 2171
        opt_17_subopt_2171_len_hex=$(printf "%x" "$((opt_17_subopt_2171_len))")
        echo -en \\x8\\x7b\\x0\\x$opt_17_subopt_2171_len_hex >> $OPTION17_FILE
        for item in "${opt_17_subopt_2171_data_array[@]}";
        do
           echo -en \\x$item >> $OPTION17_FILE
        done
     fi
  fi
  dhcpe $OPTION17_FILE
fi

if [ "$SRV_OPTION24" != "" ]; then
    echo "Option 24 $SRV_OPTION24" >> $LOGFILE
    # Replace . with : for splitting and finding lengths of FQDN parts
    # This needs to be done to avoid splitting with IFS='.' which
    #  does not work and produces script errors. We use modified
    #  opt_24_mod for splitting the FQDN and further processing
    opt_24_mod=${SRV_OPTION24//./:}
    opt_24_len=${#SRV_OPTION24}
    opt_24_len=$((opt_24_len+4))
    opt_24_len_hex=$(printf "%x" "$((opt_24_len))")
    echo -en \\x0\\x18\\x$opt_24_len_hex\\x0 >> $OPTION24_FILE
    IFS=':'
    read -ra opt_24_array <<< "$opt_24_mod"
    for item in "${opt_24_array[@]}";
    do
       opt_24_sublen=${#item}
       opt_24_sublen_hex=$(printf "%x" "$((opt_24_sublen))")
       echo -en \\x$opt_24_sublen_hex >> $OPTION24_FILE
       echo -n "$item" >> $OPTION24_FILE
    done
    dhcpe $OPTION24_FILE
fi

if [ "$SRV_OPTION39" != "" ]; then
    echo "Option 39 $SRV_OPTION39" >> $LOGFILE
    # Replace . with : for splitting and finding lengths of FQDN parts
    # This needs to be done to avoid splitting with IFS='.' which
    #  does not work and produces script errors. We use modified
    #  opt_39_mod for splitting the FQDN and further processing
    opt_39_mod=${SRV_OPTION39//./:}
    opt_39_len=${#SRV_OPTION39}
    opt_39_len=$((opt_39_len+4))
    opt_39_len_hex=$(printf "%x" "$((opt_39_len))")
    echo -en \\x0\\x27\\x$opt_39_len_hex\\x0 >> $OPTION39_FILE
    IFS=':'
    read -ra opt_39_array <<< "$opt_39_mod"
    for item in "${opt_39_array[@]}";
    do
       opt_39_sublen=${#item}
       opt_39_sublen_hex=$(printf "%x" "$((opt_39_sublen))")
       echo -en \\x$opt_39_sublen_hex >> $OPTION39_FILE
       echo -n "$item" >> $OPTION39_FILE
    done
    dhcpe $OPTION39_FILE
fi
