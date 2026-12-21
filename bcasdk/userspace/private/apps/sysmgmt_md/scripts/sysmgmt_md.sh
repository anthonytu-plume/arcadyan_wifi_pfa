#!/bin/sh

. /etc/init.d/startup_ctl.sh

case "$1" in
	start)
		start_up sysmgmt_md
		is_start_done devinfo_md diag_md epon_md gpon_md dsl_md tr69_md voice_md audio_md
		echo "Starting sysmgmt_md [stage 2] ..."
		/bin/sysmgmt_md
		start_done
		exit 0
		;;

	stop)
		echo "Stopping sysmgmt_md..."
		# smd has to shut down a lot of apps, and ppp and radvd take extra time,
		# so make timeout 8 secs.  Keep this value in sync with compMd_cleanupSysmgmt().
		/bin/send_cms_msg -r -t 8000 -c sysmgmt 0x1000080D 1010
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

