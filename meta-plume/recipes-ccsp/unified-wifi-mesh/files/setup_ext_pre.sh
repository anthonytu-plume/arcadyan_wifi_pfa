#!/bin/sh

#Ensure onewifi is up and running
while [ ! -e /tmp/wifi_initialized ] || [ ! -e /tmp/wifi_dml_complete ] ;
do
   sleep 1;
done

#Ensure backhaul connectivity is established
mesh_sta_ifaces="wifi2.3 wifi1.3 wifi0.3"
al_mac_addr=""
for iface in $mesh_sta_ifaces; do
    iw dev "$iface" info >/dev/null 2>&1 || continue
    iw dev "$iface" link 2>/dev/null | grep -in "Connected to" || continue
    al_mac_addr=$(iw dev "$iface" info | awk '/addr/ {print $2; exit}')
done
channel_exists=`iw dev | grep $al_mac_addr  -A 4 | grep channel | wc -l`
ssid_exists=`iw dev | grep $al_mac_addr -A 4 | grep ssid | wc -l`

while [ "$channel_exists" != 1 ] && [ "$ssid_exists" != 1 ] ;
do
  sleep 1;
  channel_exists=`iw dev | grep $al_mac_addr  -A 4 | grep channel | wc -l`
  ssid_exists=`iw dev | grep $al_mac_addr -A 4 | grep ssid | wc -l`
done

#Run udhcpc to get ipaddr of brlan0 interface for connected clients internet connectivity
brlan0_ip_addr=`ifconfig brlan0 | grep "inet addr:" | cut -d ':' -f2 | cut -d ' ' -f1 | wc -l`
if [ "$brlan0_ip_addr" = 0 ]; then
udhcpc -i  brlan0 -q
fi

