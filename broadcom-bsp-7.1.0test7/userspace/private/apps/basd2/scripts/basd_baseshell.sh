#!/bin/sh

### Use uboot environment parameters first.
if [ -e /proc/environment/baspurl ] 
then
	url=`cat /proc/environment/baspurl`
fi

if [ -e /proc/environment/ethaddr ] 
then
	id=`cat /proc/environment/ethaddr`
fi


case "$1" in
	start)
		date -s @980000000
		mkdir /var/bas
		echo "" > /var/bas/bas.cache
		echo "Starting basd connecting to bas-p url $url with devId $id..."
		/etc/bas_baseshell_openplat.sh &
		/etc/rgclient_baseshell_openplat.sh &
		exit 0
		;;

	stop)
		echo "Stopping basd..."
		killall rdd
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

