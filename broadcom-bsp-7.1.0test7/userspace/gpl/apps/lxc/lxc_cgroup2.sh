#!/bin/sh

case "$1" in
	start)
		echo "Starting LXC support ..."
		mount -t cgroup2 none /sys/fs/cgroup
		echo "+memory +cpu +cpuset +io" > /sys/fs/cgroup/cgroup.subtree_control
		mkdir -p /var/lib/lxc/
		mount -t tmpfs tmpfs /lib/lxc/rootfs/
		# Add required container directories here
		mkdir -p /lib/lxc/rootfs/dev \
			/lib/lxc/rootfs/proc \
			/lib/lxc/rootfs/sys \
			/lib/lxc/rootfs/var \
			/lib/lxc/rootfs/tmp \
			/lib/lxc/rootfs/bin \
			/lib/lxc/rootfs/etc \
			/lib/lxc/rootfs/lib \
			/lib/lxc/rootfs/libexec \
			/lib/lxc/rootfs/sbin \
			/lib/lxc/rootfs/usr
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

