#!/bin/sh

case "$1" in
	start)
		echo "Starting openplat_md..."
		/bin/openplat_md &
		exit 0
		;;

	stop)
		echo "Stopping openplat_md..."
		# openplat allows up to 10 seoncds for EEs to shutdown gracefully. So we set the timeout to 15 seconds here
		/bin/send_cms_msg -r -t 15000 -c openplat 0x1000080D 1008
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

