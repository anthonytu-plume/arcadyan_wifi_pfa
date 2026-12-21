#!/bin/sh
syscfg="/etc/init.d/system-config.sh"
key="KERNELVER"
kv=$(grep "^${key}=" "$syscfg" | cut -d'=' -f2)

. /etc/init.d/startup_ctl.sh

case "$1" in
	start)
		(
		  trap_err
		  insmod lib/modules/${kv}/extra/bstm.ko || true
		  insmod lib/modules/${kv}/extra/bcm_score.ko || true
		  insmod lib/modules/${kv}/kernel/net/bridge/br_netfilter.ko || true
		  insmod lib/modules/${kv}/kernel/net/bridge/netfilter/nf_conntrack_bridge.ko || true
		  start_done
		  exit 0
		)&
		;;

	stop)
		echo "Stopping bml deamon..."
		exit 0
		;;

	*)
		exit 1
		;;

esac

