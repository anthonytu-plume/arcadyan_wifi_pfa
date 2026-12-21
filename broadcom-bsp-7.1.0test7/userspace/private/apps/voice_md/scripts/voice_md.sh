#!/bin/sh

. /etc/init.d/startup_ctl.sh

case "$1" in
	start)
		start_up voice_md
		(
		  trap_err
		  /bin/voice_md > /dev/console
		  start_done
		  exit 0
		)&
		;;

	stop)
		echo "Stopping voice_md..."
		/bin/send_cms_msg -r -t 1000 -c voice 0x1000080D 1006
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

