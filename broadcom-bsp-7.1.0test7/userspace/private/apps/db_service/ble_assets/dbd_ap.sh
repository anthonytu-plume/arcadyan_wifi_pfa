#!/bin/bash

# For 47822EAP ref board, set reset_gpio to 29 (WAR: Actually setting this to -1 as part of the 47822 A0 MCM workaround)
# For 47822LEAP ref board, set reset_gpio to 3
# For 49438EAP ref board, set reset_gpio to 0
# For 49428EAP3 ref board, set reset_gpio to 13
# For 47722 ref board, set reset_gpio to 29
# For 47722L ref board, set reset_gpio to 20
# For 4711 standalone ref board, set reset_gpio to -1

# Set the BLE device and reset gpio according to the HW Platform detected
if [ -n "$(find /etc/ -name *949438EAP*)" ]; then
   PLATFORM=BCM949438EAP
   REBAUDRATE=8000000
   BLE_DEVICE=ttyH1
   RESET_GPIO=0
elif [ -n "$(find /etc/ -name *947822EAP*)" ]; then
   PLATFORM=BCM947822EAP
   REBAUDRATE=3000000
   BLE_DEVICE=ttyH1
   RESET_GPIO=-1
else
   BLE_DEVICE=ttyH0
   REBAUDRATE=3000000
   if [ -n "$(find /etc/ -name *947822LEAP*)" ]; then
      PLATFORM=BCM947822LEAP
      RESET_GPIO=3
   elif [ -n "$(find /etc/ -name *949428EAP*)" ]; then
      PLATFORM=BCM949428EAP3
      RESET_GPIO=13
   elif [ -n "$(find /etc/ -name *947722EAP*)" ]; then
      PLATFORM=BCM947722EAP
      RESET_GPIO=29
   else # *947722LEAP*
      PLATFORM=BCM947722LEAP
      RESET_GPIO=20
   fi
fi

echo "dbd_ap.sh: Detected $PLATFORM, using BLE device at /dev/$BLE_DEVICE and reset gpio $RESET_GPIO"

# To prevent interrupt storm on CPU_0, pin HS_UART IRQ to CPU_ID_3
CPU_ID_3=8

echo 1 > /dev/$BLE_DEVICE

HS_UART_IRQ=$(cat /sys/class/tty/$BLE_DEVICE/irq)

echo "Pinning HS_UART($BLE_DEVICE) IRQ($HS_UART_IRQ) to CPU_ID_3"

echo $CPU_ID_3 > /proc/irq/$HS_UART_IRQ/smp_affinity

# Create the BLE keys directory if it does not already exist
BLE_KEYS_DIR=/data/ble_keys/

if [ ! -d $BLE_KEYS_DIR ]; then
   mkdir -p $BLE_KEYS_DIR
fi

# Start db_service
echo "Starting db_service"

if [ "$RESET_GPIO" != "-1" ]; then
    RESET_ARG="-reset_gpio $RESET_GPIO"
else
    RESET_ARG=""
fi

set -x
db_service -device /dev/$BLE_DEVICE -config DualBlue_FwApp.hex $RESET_ARG -rebaudrate $REBAUDRATE -log NONE -loglevel 0 -fioroot $BLE_KEYS_DIR
set +x
