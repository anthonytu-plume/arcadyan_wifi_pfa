#!/bin/sh

. /etc/init.d/startup_ctl.sh

case "$1" in
	start)
		SYSTEMMODE=$(/bin/pspctl dump RdpaWanType)
		case "$SYSTEMMODE" in
			"EPON" | "AUTO" | "NONE")
				;;
			*)
				echo "Not in EPON/AUTO/NONE mode, skipping epon_md start."
				exit 0
				;;
		esac
		start_up epon_md
		(
		  trap_err
		  /bin/epon_md
		  start_done
		  exit 0
		)&
		;;

	stop)
		echo "Stopping epon_md..."
		/bin/send_cms_msg -r -t 1000 -c epon 0x1000080D 1004
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

