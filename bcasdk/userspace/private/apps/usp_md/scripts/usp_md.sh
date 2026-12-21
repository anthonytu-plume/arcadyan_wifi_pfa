#!/bin/sh

. /etc/init.d/startup_ctl.sh

case "$1" in
	start)
		if [ -x /bin/mdns_srvc ]; then
			echo "Starting mDNS/DNS-SD advertisement daemon (mdns_srvc)..."
			/bin/mdns_srvc &
		fi
		start_up usp_md
		(
		  trap_err
		  /bin/usp_md
		  start_done
		  exit 0
		)&
		;;

	stop)
		echo "Stopping usp_md..."
		killall obuspa > /dev/null 2>&1
		killall mdns_srvc > /dev/null 2>&1
		/bin/send_cms_msg -r -t 1000 -c usp 0x1000080D 1016
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

