#!/bin/bash
# This script is a specific configuration on 47722L for EAPFWD
#

. /bin/wlinc.sh

kconfig_exists()
{
	gunzip < /proc/config.gz | grep -q -w "^$1"
}

kconfig_exists "CONFIG_BCM_EAPFWD" || {
	echo "$0: Can only run on EAPFWD builds"
	exit 1
}

kconfig_exists "CONFIG_BCM_CROSSBOW" || {
	echo "$0: Can only run on crossbow builds"
	exit 1
}

kconfig_exists "CONFIG_BCM_CROSSBOW_FULL_OFFLOAD" && {
	echo "$0: Can only run on non-offloaded crossbow builds"
	exit 1
}

echo "$0: Configuring platform for eapfwd..."
taskset -p 4 $(pidof skb_free_task) > /dev/null
nft flush ruleset > /dev/null
fc disable > /dev/null
fc config --hw-accel 0 > /dev/null
fc flush > /dev/null
