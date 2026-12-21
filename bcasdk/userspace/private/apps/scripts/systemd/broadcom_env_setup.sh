#!/bin/sh
##########################################################################
#
# Copyright 2019 Broadcom
#
##########################################################################

############################## bootstate Settings ################################
echo "steadystate" > /proc/bootstate/reset_reason #BCM_BOOT_REASON_WATCHDOG|BCM_BOOT_PHASE_LINUX_RUN
echo 0             > /proc/bootstate/boot_failed_count 2>/dev/null || true #reset boot failed out to 0

############################## NF Settings ################################
/etc/system-config.sh start
echo "/sbin/modprobe" > /proc/sys/kernel/modprobe
