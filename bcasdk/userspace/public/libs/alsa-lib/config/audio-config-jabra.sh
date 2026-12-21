#!/bin/sh

case "$1" in
	start)
		echo "Jabra USB card is going up..."
		if [ ! -f /data/asound.conf ]
		then
			cp /share/alsa/asound.conf /data/asound.conf
		fi
		exit 0
		;;

	stop)
		echo "Jabra USB card is going down..."
		exit 1
		;;

	*)
		echo "$0: Jabra USB: unrecognized option $1"
		exit 1
		;;
esac

