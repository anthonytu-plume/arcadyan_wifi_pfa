#!/bin/sh

#This script is used to enable / start the speedtest tool
LOG_FILE=/rdklogs/logs/speedtest-init.log

log_message() {
    echo "$(date +"[%Y-%m-%d %H:%M:%S]") $1" >> $LOG_FILE
}

log_message "Enabling / Starting speedtest..."

iperf3 $1 &
