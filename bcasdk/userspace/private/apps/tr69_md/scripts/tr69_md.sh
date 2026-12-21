#!/bin/sh

. /etc/init.d/startup_ctl.sh

case "$1" in
	start)
		start_up tr69_md
		(
		  trap_err
		  /bin/tr69_md
		  start_done
		  exit 0
		)&
		;;

	stop)
		echo "Stopping tr69_md..."
		/bin/send_cms_msg -r -t 1000 -c tr69 0x1000080D 1015
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

