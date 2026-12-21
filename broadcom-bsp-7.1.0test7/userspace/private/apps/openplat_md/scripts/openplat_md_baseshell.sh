#!/bin/sh

### Use uboot environment parameters first.
if [ -e /proc/environment/ipaddr ] 
then
	ip=`cat /proc/environment/ipaddr`
	if [ -e /proc/environment/netmask ] 
	then
		mask=`cat /proc/environment/netmask`
	else
		mask="255.255.255.0"
	fi
else
	### This is only available for CFE.
	e=`cat /proc/nvram/bootline | (read a b ; echo $a)`
	e=${e##e=}
	ip=${e%%:[0-9a-f]*}
	mask="255.255.255.0"
fi

case "$1" in
	start)
		echo "Starting openplat_md..."
		/bin/openplat_md &
		sleep 5
		echo "Setting primary IP to $ip"
		dbus-send --system --dest=com.broadcom.openplat_md --type=method_call --print-reply /com/broadcom/openplat_md com.broadcom.openplat_md_modsw.SetHostEeNetworkInfo int32:8 string:'br0' string:$ip string:'' string:'' string:'' string:''
		exit 0
		;;

	stop)
		echo "Stopping openplat_md..."
		killall openplat_md
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

