#!/bin/sh
console_out=$(systemctl show --property=StandardOutput $2|grep console)
DM_DIR="/tmp/dm"

clog() {
	echo "$@"
	if [[ -z $console_out ]];then
		echo "$@" >/dev/console
	fi
}

do_wl_intf_down() {

	up_wl_ifs=$(ip -br link show up|grep wl|awk '{print $1}')
	if [[ -n $up_wl_ifs ]]; then
		for ifs in $up_wl_ifs;do
			clog "bring $ifs down for service:$1"
			wlconf $ifs down
			ifconfig $ifs down
		done
	else
		clog "all wifi interface down before $1 down"
	fi
}

if [[ $1 == "pre" ]]; then

	clog "=== Removing $2's process from being monitored ===="
	procs=/sys/fs/cgroup/systemd/system.slice/$2/cgroup.procs
	if [ -f $procs ]; then
		# Use directory locking for safe file removal
		# Use subshell to ensure automatic cleanup and avoid FD conflicts
	   (
		   # Open directory for locking (use high FD to avoid conflicts)
		   exec 200<"$DM_DIR" || {
				   clog "<$FUNCNAME> cannot open $DM_DIR for locking"
				   exit 1
		   }

		   # Acquire exclusive lock on directory (blocking)
		   flock -x 200 || {
				   clog "<$FUNCNAME> cannot acquire lock on $DM_DIR"
				   exec 200<&-
				   exit 1
		   }

			procs="$(cat $procs|grep -v $$)"
			for ps in $procs; do
				if [ -f /tmp/dm/$ps ]; then
					clog "remove $ps:$(cat /proc/$ps/comm) from monitor"
					rm -f /tmp/dm/$ps
				else
					if [ -f /proc/$ps ]; then
						clog "$ps:$(cat /proc/$ps/comm) is not under monitor"
					fi
				fi
			done
		)
	else
		echo "no $procs file"
	fi
	do_wl_intf_down $2
	clog "=== STOPPING $2 sevices done!!!==="
elif [[ $1 == "post" ]]; then
	rm -f /tmp/.wifiagent_ready
	clog "=== STOPPING $2 DONE!!!==="
	exit
fi
