#!/bin/sh

trap "" 2

#The following will be populated by buildFS during the make process:
KERNELVER=_set_by_buildFS_

configure_qoed () {
	echo 1 > /proc/sys/net/netfilter/nf_conntrack_timestamp
	echo 1 > /proc/sys/net/netfilter/nf_conntrack_acct

	# While not strictly necessary, increasing rmem max allows us to better
	# handle large bursts of netlink messages from the kernel.
	echo 8388608 > /proc/sys/net/core/rmem_max
}

set_default_rules () {
	if [ -e /data/qos_rules.yaml -o ! -w /data ]; then
		return
	fi

	cp /etc/qoed/qos_rules.yaml /data/qos_rules.yaml
}

case "$1" in
	start)
		insmod /lib/modules/$KERNELVER/extra/bcm_score.ko || true
		insmod /lib/modules/$KERNELVER/extra/bcm_bnl.ko || true
		configure_qoed
		set_default_rules
		qoed -vvv
		;;

	stop)
		killall qoed 2> /dev/null
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;
esac
