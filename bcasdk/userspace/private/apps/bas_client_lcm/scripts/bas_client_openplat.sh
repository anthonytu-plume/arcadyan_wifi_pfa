#!/bin/sh

case "$1" in
	start)
		echo "Starting rdd_client_openplat..."
		/bin/rdd_client_openplat &
		exit 0
		;;

	stop)
		echo "Stopping rdd_client_openplat..."
		killall rdd_client_openplat
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac
