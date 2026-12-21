#!/bin/sh

PHY_ETH_IFNAMES=`syscfg get lan_ethernet_physical_ifnames`
IFS=' ' read -r -a PHY_ETH_IFNAME_ARRAY <<< "$PHY_ETH_IFNAMES"
for PHY_ETH_IFNAME in "${PHY_ETH_IFNAME_ARRAY[@]}"
do
    echo "Reconfigure $PHY_ETH_IFNAME queues"
    tmctl porttmuninit --devtype 0 --if $PHY_ETH_IFNAME
    tmctl porttminit --devtype 0 --if $PHY_ETH_IFNAME --numqueues 8 --flag 1 
done
