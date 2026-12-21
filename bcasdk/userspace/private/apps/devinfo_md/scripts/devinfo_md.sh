#!/bin/sh

. /etc/init.d/startup_ctl.sh

case "$1" in
	start)
		start_up devinfo_md
		(
		  trap_err
		  /bin/devinfo_md
		  start_done
		  exit 0
		)&
		;;

	stop)
		echo "Stopping devinfo_md..."
		/bin/send_cms_msg -r -t 1000 -c devinfo 0x1000080D 1001
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

