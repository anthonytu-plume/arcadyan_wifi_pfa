#!/bin/sh

case "$1" in
	start)
		echo "Starting rdd_rds..."
		/etc/bas_rds_baseshell_openplat.sh &
		exit 0
		;;

	stop)
		echo "Stopping rdd_rds..."
		killall rdd_rds
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac
