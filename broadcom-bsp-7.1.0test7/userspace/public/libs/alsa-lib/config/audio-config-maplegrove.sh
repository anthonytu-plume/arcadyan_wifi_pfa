#!/bin/sh

case "$1" in
	start)
		echo "MapleGrove card is going up..."
		if [ ! -f /data/asound.conf ]
		then
			cp /share/alsa/asound.conf /data/asound.conf
		fi
		exit 0
		;;

	stop)
		echo "MapleGrove card is going down..."
		exit 1
		;;

	*)
		echo "$0: MapleGrove: unrecognized option $1"
		exit 1
		;;
esac

