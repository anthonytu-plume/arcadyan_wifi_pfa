#!/bin/sh

. /etc/init.d/startup_ctl.sh

case "$1" in
	start)
		start_up audio_md
		(
		  trap_err
		  /bin/audio_md 
		  start_done
		  exit 0
		)&
		;;

	stop)
		echo "Stopping audio_md..."
		killall audio_md 
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

