#!/bin/sh

if [ ! -f /nvram/wifi_defaults.txt ]; then
   cp /usr/ccsp/wifi/wifi_defaults.txt /nvram
fi
# Refresh InterfaceMap for hitless dual mesh_sta naming.
#
# Upgrade (pre-CORE-2490 -> this image):
#   Old maps use mesh_sta_5g / mesh_sta_2g. Refresh when primary/backup are
#   missing so the running image gets mesh_sta_primary / mesh_sta_backup.
#   UWM also accepts the legacy names as aliases if an old map is still present.
#
# Downgrade (this image -> older image without primary/backup):
#   Older onewifi_pre_start_em_ext.sh looks for mesh_sta_2g and will replace
#   /nvram/InterfaceMap.json from that image's /usr/ccsp/wifi/InterfaceMap.json
#   when mesh_sta_2g is absent - so primary/backup maps self-heal on downgrade.
#
# Always copy from the image when the on-disk map is incomplete for this build.
if [ ! -f /nvram/InterfaceMap.json ] ||    ! grep -q 'mesh_sta_primary' /nvram/InterfaceMap.json 2>/dev/null ||    ! grep -q 'mesh_sta_backup' /nvram/InterfaceMap.json 2>/dev/null; then
   cp /usr/ccsp/wifi/InterfaceMap.json /nvram
fi
if [ ! -f /nvram/EasymeshCfg.json ]; then
   cp /usr/ccsp/EasyMesh/EasymeshCfg.json /nvram
fi
if [ ! -f /nvram/Data_Elements_JSON_Schema_v3.0.json ]; then
   cp /usr/ccsp/wifi/Data_Elements_JSON_Schema_v3.0.json /nvram
fi

sleep 5

# Derive a locally-administered MAC from a base when mac_addresses.txt lacks an entry.
# Pattern matches existing Filogic wifiX.Y allocation (3rd octet = radio<<4 | vap).
derive_mac() {
    base_mac="$1"
    radio_idx="$2"
    vap_idx="$3"
    if [ -z "$base_mac" ]; then
        echo ""
        return
    fi
    o1=$(echo "$base_mac" | cut -d: -f1)
    o2=$(echo "$base_mac" | cut -d: -f2)
    o4=$(echo "$base_mac" | cut -d: -f4)
    o5=$(echo "$base_mac" | cut -d: -f5)
    o6=$(echo "$base_mac" | cut -d: -f6)
    o3=$(printf "%02x" $(( (radio_idx << 4) | vap_idx )))
    # bump last byte so STA ifaces stay unique vs AP VAPs on same radio
    o6=$(printf "%02x" $(( (0x$o6 + vap_idx + 1) & 0xff )))
    echo "${o1}:${o2}:${o3}:${o4}:${o5}:${o6}"
}

get_mac() {
    name="$1"
    mac=$(awk -v n="$name" '$1 == n { print $2; exit }' /nvram/mac_addresses.txt 2>/dev/null)
    echo "$mac"
}

iw phy phy0 interface add wifi0 type __ap
iw phy phy0 interface add wifi0.1 type __ap
iw phy phy0 interface add wifi0.2 type __ap
iw phy phy0 interface add wifi0.3 type __ap
iw phy phy0 interface add wifi1 type __ap
iw phy phy0 interface add wifi1.1 type __ap
iw phy phy0 interface add wifi1.2 type __ap
iw phy phy0 interface add wifi1.3 type __ap
iw phy phy0 interface add wifi2 type __ap
iw phy phy0 interface add wifi2.1 type __ap
iw phy phy0 interface add wifi2.2 type __ap
iw phy phy0 interface add wifi2.3 type __ap
iw phy phy0 interface add mld0 type __ap radios all

#Obtain the wifi mac address
wifi0_mac=`get_mac wifi0`
wifi0_1_mac=`get_mac wifi0.1`
wifi0_2_mac=`get_mac wifi0.2`
wifi0_3_mac=`get_mac wifi0.3`
wifi1_mac=`get_mac wifi1`
wifi1_1_mac=`get_mac wifi1.1`
wifi1_2_mac=`get_mac wifi1.2`
wifi1_3_mac=`get_mac wifi1.3`
wifi2_mac=`get_mac wifi2`
wifi2_1_mac=`get_mac wifi2.1`
wifi2_2_mac=`get_mac wifi2.2`
wifi2_3_mac=`get_mac wifi2.3`

# Fallback MACs for new mesh_sta ifaces when not present in mac_addresses.txt
if [ -z "$wifi0_3_mac" ]; then
    wifi0_3_mac=$(derive_mac "${wifi0_mac:-$wifi0_2_mac}" 0 3)
    [ -n "$wifi0_3_mac" ] && echo "wifi0.3 $wifi0_3_mac" >> /nvram/mac_addresses.txt
fi
if [ -z "$wifi2_3_mac" ]; then
    wifi2_3_mac=$(derive_mac "${wifi2_mac:-$wifi2_2_mac}" 2 3)
    [ -n "$wifi2_3_mac" ] && echo "wifi2.3 $wifi2_3_mac" >> /nvram/mac_addresses.txt
fi

#Update the mac address using ip link command
ifconfig wifi0 down
ifconfig wifi0.1 down
ifconfig wifi0.2 down
ifconfig wifi0.3 down
ifconfig wifi1 down
ifconfig wifi1.1 down
ifconfig wifi1.2 down
ifconfig wifi1.3 down
ifconfig wifi2 down
ifconfig wifi2.1 down
ifconfig wifi2.2 down
ifconfig wifi2.3 down

ip link set dev wifi0 address $wifi0_mac
ip link set dev wifi0.1 address $wifi0_1_mac
ip link set dev wifi0.2 address $wifi0_2_mac
ip link set dev wifi0.3 address $wifi0_3_mac
ip link set dev wifi1 address $wifi1_mac
ip link set dev wifi1.1 address $wifi1_1_mac
ip link set dev wifi1.2 address $wifi1_2_mac
ip link set dev wifi1.3 address $wifi1_3_mac
ip link set dev wifi2 address $wifi2_mac
ip link set dev wifi2.1 address $wifi2_1_mac
ip link set dev wifi2.2 address $wifi2_2_mac
ip link set dev wifi2.3 address $wifi2_3_mac

ifconfig wifi0 up
ifconfig wifi0.1 up
ifconfig wifi0.2 up
ifconfig wifi0.3 up
ifconfig wifi1 up
ifconfig wifi1.1 up
ifconfig wifi1.2 up
ifconfig wifi1.3 up
ifconfig wifi2 up
ifconfig wifi2.1 up
ifconfig wifi2.2 up
ifconfig wifi2.3 up

# Set MLD interface address as wifi2 MAC address + 1
prefix="${wifi2_mac%:*}"
last_byte="${wifi2_mac##*:}"

new_byte=$(printf "%02X" $(( (0x$last_byte + 1) & 0xFF )))
new_mac="$prefix:$new_byte"

ip link set dev "mld0" down
ip link set dev "mld0" address "$new_mac"

#To update al_mac addr in EasymesgCfg.json (keep AL on primary 5G mesh_sta)
al_mac_addr=`cat /nvram/EasymeshCfg.json | grep AL_MAC_ADDR  | cut -d '"' -f4`
al_mac=`iw dev wifi1.3 info | grep addr | cut -d ' ' -f2`
sed -i "s/$al_mac_addr/$al_mac/g" /nvram/EasymeshCfg.json

exit 0
