#!/bin/sh

case "$1" in
	start)
		echo "Starting bas_rg..."
		/bin/bas_rg &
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
