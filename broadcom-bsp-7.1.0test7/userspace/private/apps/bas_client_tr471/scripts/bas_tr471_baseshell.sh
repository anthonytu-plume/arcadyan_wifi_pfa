#!/bin/sh

case "$1" in
	start)
		echo "Starting rdd_tr471..."
		/etc/bas_tr471_baseshell_openplat.sh &
		exit 0
		;;

	stop)
		echo "Stopping rdd_tr471..."
		killall rdd_tr471
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac
