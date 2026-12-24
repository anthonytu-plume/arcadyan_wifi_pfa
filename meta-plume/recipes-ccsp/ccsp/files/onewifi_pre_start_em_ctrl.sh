#!/bin/sh

SRC=/usr/ccsp/EasyMesh/Data_Elements_JSON_Schema_v3.0.json
DST=/nvram/Data_Elements_JSON_Schema_v3.0.json

HASH1=$(md5sum "$SRC" | awk '{print $1}')
HASH2=$(md5sum "$DST" | awk '{print $1}')

if [ ! -f /nvram/wifi_defaults.txt ]; then
   cp /usr/ccsp/wifi/wifi_defaults.txt /nvram
fi
if [ ! -f /nvram/InterfaceMap.json ] ||
   ! cmp -s /usr/ccsp/wifi/InterfaceMap.json /nvram/InterfaceMap.json; then
   cp /usr/ccsp/wifi/InterfaceMap.json /nvram
fi
if [ ! -f /nvram/EasymeshCfg.json ]; then
   cp /usr/ccsp/EasyMesh/EasymeshCfg.json /nvram
fi
if [ ! -f /nvram/Reset.json ]; then
   cp /usr/ccsp/EasyMesh/Reset.json /nvram
fi
if [ ! -d /nvram/static ]; then
   cp -rf /usr/ccsp/EasyMesh/static /nvram
fi
if [ ! -f /nvram/test_cert.crt ]; then
   cp /usr/ccsp/EasyMesh/test_cert.crt /nvram
   cp /usr/ccsp/EasyMesh/create-cert /nvram
   cp /usr/ccsp/EasyMesh/test_cert.key /nvram
fi
if [ ! -f "$DST" ]; then
   cp -f "$SRC" "$DST"
fi

if [ "$HASH1" != "$HASH2" ]; then
  echo "MISMATCH: Files are different"
  cp -f "$SRC" "$DST"
fi

sleep 20

get_mac() {
   awk -v n="$1" '$1 == n { print $2; exit }' /nvram/mac_addresses.txt 2>/dev/null
}

# Filogic allocation: third octet identifies radio/slot. The local bit
# prevents collision with factory-assigned addresses.
derive_mac() {
   base_mac="$1"
   radio_idx="$2"
   vap_slot="$3"
   [ -n "$base_mac" ] || return

   o1=$(printf "%02x" $((0x$(echo "$base_mac" | cut -d: -f1) | 0x02)))
   o2=$(echo "$base_mac" | cut -d: -f2)
   o4=$(echo "$base_mac" | cut -d: -f4)
   o5=$(echo "$base_mac" | cut -d: -f5)
   o6=$(echo "$base_mac" | cut -d: -f6)
   o3=$(printf "%02x" $(((radio_idx << 4) | vap_slot)))
   o6=$(printf "%02x" $(((0x$o6 + vap_slot + 1) & 0xff)))
   echo "${o1}:${o2}:${o3}:${o4}:${o5}:${o6}"
}

persist_onboarding_mac() {
   name="$1"
   mac="$2"
   [ -n "$mac" ] || return 1
   if awk -v n="$name" -v m="$mac" '$1 != n && tolower($2) == tolower(m) { found=1 } END { exit !found }' \
      /nvram/mac_addresses.txt 2>/dev/null; then
      echo "Refusing duplicate onboarding MAC $mac for $name" >&2
      return 1
   fi
   echo "$name $mac" >> /nvram/mac_addresses.txt
}

iw phy phy0 interface add wifi0 type __ap
iw phy phy0 interface add wifi0.1 type __ap
iw phy phy0 interface add wifi0.2 type __ap
[ -d /sys/class/net/wifi0.4 ] || iw phy phy0 interface add wifi0.4 type __ap
iw phy phy0 interface add wifi1 type __ap
iw phy phy0 interface add wifi1.1 type __ap
iw phy phy0 interface add wifi1.2 type __ap
iw phy phy0 interface add wifi1.3 type __ap
[ -d /sys/class/net/wifi1.4 ] || iw phy phy0 interface add wifi1.4 type __ap
iw phy phy0 interface add wifi2 type __ap
iw phy phy0 interface add wifi2.1 type __ap
iw phy phy0 interface add wifi2.2 type __ap
iw phy phy0 interface add mld0 type __ap radios all

#Obtain the wifi mac address
wifi0_mac=`cat /nvram/mac_addresses.txt | grep -a wifi0 | cut -d " " -f 2 | head -n1`
wifi0_1_mac=`cat /nvram/mac_addresses.txt | grep -a wifi0.1 | cut -d " " -f 2 | head -n1`
wifi0_2_mac=`cat /nvram/mac_addresses.txt | grep -a wifi0.2 | cut -d " " -f 2 | head -n1`
wifi0_4_mac=`get_mac wifi0.4`
wifi1_mac=`cat /nvram/mac_addresses.txt | grep -a wifi1 | cut -d " " -f 2 | head -n1`
wifi2_mac=`cat /nvram/mac_addresses.txt | grep -a wifi2 | cut -d " " -f 2 | head -n1`
wifi1_1_mac=`cat /nvram/mac_addresses.txt | grep -a wifi1.1 | cut -d " " -f 2 | head -n1`
wifi1_2_mac=`cat /nvram/mac_addresses.txt | grep -a wifi1.2 | cut -d " " -f 2 | head -n1`
wifi1_3_mac=`cat /nvram/mac_addresses.txt | grep -a wifi1.3 | cut -d " " -f 2 | head -n1`
wifi1_4_mac=`get_mac wifi1.4`
wifi2_1_mac=`cat /nvram/mac_addresses.txt | grep -a wifi2.1 | cut -d " " -f 2 | head -n1`
wifi2_2_mac=`cat /nvram/mac_addresses.txt | grep -a wifi2.2 | cut -d " " -f 2 | head -n1`

if [ -z "$wifi0_4_mac" ]; then
   wifi0_4_mac=$(derive_mac "$wifi0_mac" 0 4)
   persist_onboarding_mac wifi0.4 "$wifi0_4_mac" || wifi0_4_mac=""
fi
if [ -z "$wifi1_4_mac" ]; then
   wifi1_4_mac=$(derive_mac "$wifi1_mac" 1 4)
   persist_onboarding_mac wifi1.4 "$wifi1_4_mac" || wifi1_4_mac=""
fi

#Update the mac address using ip link command
ifconfig wifi0 down
ifconfig wifi0.1 down
ifconfig wifi0.2 down
ifconfig wifi0.4 down
ifconfig wifi1 down
ifconfig wifi1.1 down
ifconfig wifi1.2 down
ifconfig wifi1.3 down
ifconfig wifi1.4 down
ifconfig wifi2 down
ifconfig wifi2.1 down
ifconfig wifi2.2 down

ip link set dev wifi0 address $wifi0_mac
ip link set dev wifi0.1 address $wifi0_1_mac
ip link set dev wifi0.2 address $wifi0_2_mac
[ -n "$wifi0_4_mac" ] && ip link set dev wifi0.4 address "$wifi0_4_mac"
ip link set dev wifi1 address $wifi1_mac
ip link set dev wifi1.1 address $wifi1_1_mac
ip link set dev wifi1.2 address $wifi1_2_mac
ip link set dev wifi1.3 address $wifi1_3_mac
[ -n "$wifi1_4_mac" ] && ip link set dev wifi1.4 address "$wifi1_4_mac"
ip link set dev wifi2 address $wifi2_mac
ip link set dev wifi2.1 address $wifi2_1_mac
ip link set dev wifi2.2 address $wifi2_2_mac

ifconfig wifi0 up
ifconfig wifi0.1 up
ifconfig wifi0.2 up
ifconfig wifi1 up
ifconfig wifi1.1 up
ifconfig wifi1.2 up
ifconfig wifi1.3 up
ifconfig wifi2 up
ifconfig wifi2.1 up
ifconfig wifi2.2 up

# Set MLD interface address as wifi2 MAC address + 1
prefix="${wifi2_mac%:*}"
last_byte="${wifi2_mac##*:}"

new_byte=$(printf "%02X" $(( (0x$last_byte + 1) & 0xFF )))
new_mac="$prefix:$new_byte"

ip link set dev "mld0" down
ip link set dev "mld0" address "$new_mac"

exit 0
