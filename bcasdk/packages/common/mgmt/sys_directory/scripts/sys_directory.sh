#!/bin/sh

. /etc/init.d/startup_ctl.sh

case "$1" in
	start)
		start_up sys_directory
		is_start_done dbus ubus
		echo "Starting sys_directory [stage 2] ..."
		/bin/sys_directory
		start_done
		exit 0
		;;

	stop)
		echo "Stopping sys_directory..."
		killall sys_directory
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

