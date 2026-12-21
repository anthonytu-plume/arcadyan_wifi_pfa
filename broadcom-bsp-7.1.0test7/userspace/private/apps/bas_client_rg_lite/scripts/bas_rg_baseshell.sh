#!/bin/sh

case "$1" in
	start)
		echo "Starting bas_rg..."
		/etc/bas_rg_baseshell_openplat.sh &
		exit 0
		;;

	stop)
		echo "Stopping bas_rg..."
		killall bas_rg
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac
