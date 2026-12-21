#!/bin/sh

case "$1" in
	start)
		echo "Starting bbcd..."
		/bin/bbcd &
		exit 0
		;;

	stop)
		echo "Stopping bbcd..."
		killall bbcd
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

