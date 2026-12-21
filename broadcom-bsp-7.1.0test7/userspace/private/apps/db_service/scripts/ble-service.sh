#!/bin/bash

WL_2G_INTF=""
WL0_47722_DEVID=0x6037
WL1_47722_DEVID=0x6035
BLE_KEYS_DIR=/data/ble_keys
WoBLE_STATUS=0

IS_MFGTEST_BUILD=$(find /etc/ -name *WLMFGTEST*)

IS_49438_PLATFORM=$(find /etc/ -name *49438EAP*)
IS_47822_PLATFORM=$(find /etc/ -name *47822EAP*)
IS_47822L_PLATFORM=$(find /etc/ -name *47822LEAP*)

# For WLAN MFGTEST builds, DO NOT enable BLE by default
is_wlan_mfgtest_build()
{
   if [ -n "$IS_MFGTEST_BUILD" ]; then
      echo "ble-service.sh: WLAN MFGTEST build detected, BLE will not be enabled!"
      exit 1
   fi
}

# Before proceeding, need to make sure 2G wl is up
is_wl_up()
{
   echo "ble-service.sh: checking for the 2G wl interface"

   j=0
   while true; do
      if wl --all band|grep 2G; then
         WL_2G_INTF=$(wl --all band|grep 2G)

         # Truncate the string to only get the 1st wl interface found
         WL_2G_INTF=$(echo $WL_2G_INTF | cut -d " " -f 2)

         break
      elif [ $j -gt 200 ]; then
         echo "ble-service.sh: ERR: No 2G interface found, timeout!"
         exit 1
      else
         usleep 100000
      fi
      let j+=1
   done
   echo "ble-service.sh: 2G wl interface found= $WL_2G_INTF"
}

# Checks if coex is enabled
check_if_coex_enabled()
{
   # Get the boardflags settings from nvram
   BOARDFLAGS=$(wl -i $WL_2G_INTF dump wlc | grep -w boardflags)

   # If no boardflags nvram varibles found then exit
   if [ -z "$BOARDFLAGS" ]; then
      echo "ble-service.sh: ERR: No boardflags nvram variable found!"
      exit 1
   fi

   echo "ble-service.sh: BOARDFLAGS= $BOARDFLAGS"

   # Get the boardflags value to check the coex_enable bit, ie bit[0] of boardflags
   coex_enable=$(echo $BOARDFLAGS | cut -d " " -f 8)

   # Using modulus 2 to see if bit[0] is set
   if [ $((coex_enable % 2)) -ne 0 ]; then
      echo "ble-service.sh: coex is enabled"
   else
      echo "ble-service: WARNING: coex not enabled ! BLE service will not be enabled !"
      exit 1
   fi
}

# Configure the pinmux settings
pinmux_configure()
{
   # First check if this is the BCM47722, else return
   BCM47722=$(wl --all revinfo | grep -w 0x6765)
   if [ -z "$BCM47722" ]; then
      echo "ble-service.sh: BCM47722 not found therefore skipping pinmux configuration"
      return 0
   fi

   # Use the pinmux-select utility to configure the pinmux
   PINMUXSELECT_DIR=/sys/kernel/debug/pinctrl/*.pinctrl-pinctrl-bcmbca
   PINMUXSELECT=pinmux-select
   CURRENT_DIR=$(pwd)
   
   # Get the chipnum of the 2G wl interface
   CHIPNUM=$(wl -i $WL_2G_INTF revinfo | grep -w chipnum | cut -d " " -f 2)
   echo "ble-service.sh: chipnum of 2G wl interface is $CHIPNUM"

   if [ $CHIPNUM = "0x6765" ]; then
      # Get the deviceid
      DEVID=$(wl -i $WL_2G_INTF revinfo | grep -w deviceid | cut -d " " -f 2)

      if [ $DEVID = $WL1_47722_DEVID ]; then
         echo "ble-service.sh: the 47722 default 2G interface (wl1) is being used so no reconfig of pinmux needed"
         return 0
      else
         echo "ble-service.sh: reconfiguring 47722 pinmux config to WIFI0_SECI_IN/OUT"
         cd $PINMUXSELECT_DIR
         echo "BCMBCA_PINCTRL_GROUP_022 BCMBCA_PINCTRL_FUNCTION_06" > $PINMUXSELECT
         echo "BCMBCA_PINCTRL_GROUP_030 BCMBCA_PINCTRL_FUNCTION_06" > $PINMUXSELECT
         cd $CURRENT_DIR
      fi
   else
      echo "ble-service.sh: using external radio card, reconfiguring 47722 pinmux config to GPIO"
      cd $PINMUXSELECT_DIR
      echo "BCMBCA_PINCTRL_GROUP_022 BCMBCA_PINCTRL_FUNCTION_04" > $PINMUXSELECT
      echo "BCMBCA_PINCTRL_GROUP_030 BCMBCA_PINCTRL_FUNCTION_04" > $PINMUXSELECT
      cd $CURRENT_DIR
      echo "ble-service.sh: WARNING: since using external radio card, be sure to install jumpers on J1711 & J1712"
   fi

   # Dump the pinmux configuration
   GPIO_22_CFG=$(echo $(sw 0xff800554 0; sw 0xff800558 0x16; sw 0xff80055c 0x23; dw 0xff800560) | cut -c 1-)
   GPIO_30_CFG=$(echo $(sw 0xff800554 0; sw 0xff800558 0x1e; sw 0xff80055c 0x23; dw 0xff800560) | cut -c 1-)
   echo "ble-service.sh: pinmux config dump --> (GPIO_22= $GPIO_22_CFG), (GPIO_30= $GPIO_30_CFG)"
}

# Start db_service
start_db_service()
{
   # Create the BLE link/identity keys directory if it does not exist
   if [ ! -d $BLE_KEYS_DIR ]; then
      mkdir $BLE_KEYS_DIR
   fi

   echo "ble-service.sh: deleting log file from /var/log/ before restarting db_service"
   rm /var/log/db_service-*.log

   (cd /etc/ble; ./dbd_ap.sh &)
   usleep 100000
}

# Stop db_service
stop_db_service()
{
   # Check if WiFi7 platform and if ble_service is configured
   if [ ! -f "$IS_49438_PLATFORM" ] && [ ! -f "$IS_47822_PLATFORM" ] && [ ! -f "$IS_47822L_PLATFORM" ]; then
      # Get the ble_service nvram variable
      ble_services_config=$(nvram get ble_service)

      if [ -z "$ble_services_config" ]; then
         # If ble_service not found, try kget
         ble_services_config=$(nvram kget ble_service)
      fi

      if [ -n "$ble_services_config" ] && [ $ble_services_config -eq 1 ]; then
         # Send Stop BLE services command first
         hcicmd 01 1c fd 06 fa 06 ff 0b 2c 02
         usleep 100000
      fi
   fi
   
   # Send SIGTERM to db_service	
   killall db_service
   
   usleep 2000000
}

# Check/Wait for db_service to complete downloading of the BT FW.
# Usually completes w/in 10s when using a 3M baudrate, but using
# 20s timeout to give some buffer.
is_db_service_ready()
{
   j=0
   while true; do
      if grep -q "Download complete" /var/log/db_service-*.log; then
         break
      elif [ $j -gt 200 ]; then
         echo "ble-service.sh: ERR: Waiting for db_service ready, timeout!"
         exit 1
      else
         usleep 100000
      fi
      let j+=1
   done
   echo "ble-service.sh: db_service started successfully"
}

# Set btc_mode to enable the PTA for the 2G wl interface
set_btc_mode()
{
   # Set the btc_mode if not already set
   btc_mode=$(wl -i $WL_2G_INTF btc_mode)
   if [ -z "$btc_mode" ] || [ $btc_mode -eq 0 ]; then
      wl -i $WL_2G_INTF btc_mode 5
      btc_mode=$(wl -i $WL_2G_INTF btc_mode)
      echo "ble-service.sh: $WL_2G_INTF btc_mode set to $btc_mode"
   else
      echo "ble-service.sh: $WL_2G_INTF btc_mode previously set to $btc_mode"
   fi
}

# Write the BD_ADDR
write_bd_addr()
{
   bdaddr=$(nvram get wl0_hwaddr)
   bdaddr=${bdaddr//:/' '}
   bdaddr=$(echo "$bdaddr" | cut -c 10-17)

   hcicmd 01 01 fc 06 $bdaddr A0 11 47
}

# Check nvram if BLE services are enabled.
enable_ble_services()
{
   # Get the ble_service nvram variable
   ble_services_config=$(nvram get ble_service)

   if [ -z "$ble_services_config" ]; then
      # If ble_service not found, try kget
      ble_services_config=$(nvram kget ble_service)
   fi

   if [ -z "$ble_services_config" ] || [ $ble_services_config -eq 0 ]; then
      echo "ble-service.sh: No BLE serivces configured ble_service=$ble_services_config"
      return 0
   fi

   # Set the BD_ADDR first
   write_bd_addr

   # Configure the Parallel Core Operational mode to BLE activities on Core 1 (primary) and 15.4 activities on Core 0 (secondary)
   hcicmd 01 6B FE 08 AA AA 00 00 00 00 00 01

   # Configure the Eddystone service with an advertising interval of 500ms
   hcicmd 01 1C FD 10 FA 11 FF 00 2C 04 2C 01 2C 02 D0 2C 02 D0 2C 7F

   # Configure the Observer service with a scan interval of 130ms and a scan window of 5ms
   hcicmd 01 1C FD 12 FA 11 FF 00 2C 04 2C 03 2C 01 2C 00 2C 00 D0 2C 00 08

   # Enable EddyStone and Central BLE services
   hcicmd 01 1C FD 10 FA 11 FF 00 2C 03 2C 00 2C 01 2C 00 2C 01 2C 01 

   echo "ble-service.sh: Enabled EddyStone and Central BLE services ble_service=$ble_services_config"
}

# Enable WoBLE mode - WiFi8 EAP platforms (49438 and 47822) ONLY
enable_woble()
{
   # Check for WiFi8 EAP platform
   if [ ! -f "$IS_49438_PLATFORM" ] && [ ! -f "$IS_47822_PLATFORM" ]; then
      echo "ble-service.sh: ERR: WoBLE Not Supported!"
      exit 1
   fi

   # Send the EAP Wake On BLE VSC to the BCM4711
   hcicmd 01 1C FD 04 FB 09 00 00
   
   WoBLE_STATUS=$?

   if [ $WoBLE_STATUS -eq 1 ]; then
      # Write a '1' to the woble_enbled file indicating WoBLE is enabled
      echo $WoBLE_STATUS > /var/log/woble_enabled
   elif [ $WoBLE_STATUS -eq 255 ]; then
      # hcicmd returns -1 if failed to connect to db_service. In this case
      # need to set WoBLE_STATUS to 0 to reflect WoBLE error back to caller
      WoBLE_STATUS=0
   fi
}

# Enable Isolation Silent mode - WiFi8 EAP platforms (49438 and 47822) ONLY
enable_isolation_silent_mode()
{
   # Check for WiFi8 EAP platform
   if [ ! -f "$IS_49438_PLATFORM" ] && [ ! -f "$IS_47822_PLATFORM" ]; then
      echo "ble-service.sh: ERR: WoBLE Not Supported!"
      exit 1
   fi

   # Send the EAP Set Isolation Silent mode VSC to the BCM4711
   hcicmd 01 1C FD 04 FB 0A 00 00

   # To ensure we wait for hcicmd to return, save the status
   WoBLE_STATUS=$?

   # Write a '1' to the woble_enbled file indicating WoBLE is enabled
   echo 1 > /var/log/woble_enabled
}


case "$1" in
	start)
		# Skip BLE initialization for now on the BCM947822EAP platform
		if [ -n "$(find /etc/ -name '*47822EAP*' -print -quit 2>/dev/null)" ]; then
			echo "ble-service.sh: Skipping BLE initialization on the BCM947822EAP platform..."
			exit 0
		fi
		
		# Perform WiFi7 platform initialization
		if [ ! -f "$IS_49438_PLATFORM" ] && [ ! -f "$IS_47822_PLATFORM" ] && [ ! -f "$IS_47822L_PLATFORM" ]; then
			is_wlan_mfgtest_build
			is_wl_up
			check_if_coex_enabled
			pinmux_configure
		fi
		
		# Start BLE Dual Blue Daemon
		start_db_service
		is_db_service_ready

		# Set coex mode and enable BLE services on WiFi7 platform only
		if [ ! -f "$IS_49438_PLATFORM" ] && [ ! -f "$IS_47822_PLATFORM" ] && [ ! -f "$IS_47822L_PLATFORM" ]; then
			set_btc_mode
			enable_ble_services
		else
			# Write a '0' to the woble_enbled file indicating WoBLE is disabled
			echo 0 > /var/log/woble_enabled
		fi

		exit 0
		;;

	stop)
		echo "$0: Stopping db_service..."
		stop_db_service

		exit 0
		;;

	restart)
		echo "$0: Restarting db_service..."
		
		# Stop the BLE Dual Blue Daemon
		stop_db_service

		# Perform WiFi7 platform initialization
		if [ ! -f "$IS_49438_PLATFORM" ] && [ ! -f "$IS_47822_PLATFORM" ] && [ ! -f "$IS_47822L_PLATFORM" ]; then
			is_wlan_mfgtest_build
			is_wl_up
			check_if_coex_enabled
			pinmux_configure
		else
			# Write a '0' to the woble_enbled file indicating WoBLE is disabled
			echo 0 > /var/log/woble_enabled
		fi
		
		# Start BLE Dual Blue Daemon
		start_db_service
		is_db_service_ready

		# Set coex mode and enable BLE services on WiFi7 platform only
		if [ ! -f "$IS_49438_PLATFORM" ] && [ ! -f "$IS_47822_PLATFORM" ] && [ ! -f "$IS_47822L_PLATFORM" ]; then
			set_btc_mode
			enable_ble_services
		fi

		exit 0
		;;

	woble_enable)
		echo "$0: Attempting to enable WoBLE"
		enable_woble

		# Stop db_service only if entered WoBLE mode successfully
		if [ $WoBLE_STATUS -eq 1 ]; then
			stop_db_service
		fi

		exit $WoBLE_STATUS
		;;
		
	iso_silent_mode)
		echo "$0: Attempting to put the 4711 in Isolation Silent mode"
		enable_isolation_silent_mode
		stop_db_service

		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;
esac


