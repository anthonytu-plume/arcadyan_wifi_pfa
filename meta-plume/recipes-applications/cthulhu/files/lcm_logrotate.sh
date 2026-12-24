#!/bin/sh
# CORE-3183: hourly size check for the LCM container logs.
#
# The image also runs logrotate from systemd's logrotate.timer, but that fires
# only daily, which is too coarse for the 3 MiB size trigger: a chatty
# container can grow far past it between runs. Checking hourly from cron keeps
# the job in line with the other RDK log handling (log_hourly.sh, log_handle.sh)
# and leaves the cadence of every other logrotate rule untouched.
#
# The shared state file is harmless: logrotate tracks state per log file and
# the rule is size-triggered, so an extra run simply finds nothing to do.

[ -d /lcm/cthulhu/syslogng/logs ] || exit 0

/usr/sbin/logrotate /etc/logrotate.d/lcm-containers
