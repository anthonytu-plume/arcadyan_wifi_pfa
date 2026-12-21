#!/bin/sh

. /etc/init.d/startup_ctl.sh

case "$1" in
	start)
		SYSTEMMODE=$(/bin/pspctl dump RdpaWanType)
		case "$SYSTEMMODE" in
			"GPON" | "XGPON1" | "NGPON2" | "XGS" | "HSP" | "25GS" | "AUTO" | "NONE")
				;;
			*)
				echo "Not in GPON/AUTO/NONE mode, skipping gpon_md start."
				exit 0
				;;
		esac
		start_up gpon_md
		(
		  trap_err
		  /bin/gpon_md
		  start_done
		  exit 0
		)&
		;;

	stop)
		echo "Stopping gpon_md..."
		/bin/send_cms_msg -r -t 5000 -c gpon 0x1000080D 1003
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

