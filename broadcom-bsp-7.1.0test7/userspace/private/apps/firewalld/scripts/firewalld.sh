#!/bin/sh

case "$1" in
	start)
		echo "Starting firewalld..."
		/bin/firewalld &
		exit 0
		;;

	stop)
		echo "Stopping firewalld..."
		killall firewalld
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

