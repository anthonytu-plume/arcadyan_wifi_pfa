#!/bin/sh
#
# tr181-qos-brcm.sh
#
# Startup script for tr181-qos-brcm Ambiorix plugin
# This module provides full QoS functionality for Neo BDK
#
# Copyright (c) 2026 Broadcom. All Rights Reserved.
#

name="tr181-qos-brcm"

case "$1" in
    start|boot)
        echo "Starting ${name}..."
        ${name} -D
        exit 0
        ;;
    
    stop|shutdown)
        echo "Stopping ${name}..."
        if [ -f /var/run/${name}.pid ]; then
            kill $(cat /var/run/${name}.pid) 2>/dev/null
            rm -f /var/run/${name}.pid
        else
            killall ${name} 2>/dev/null
        fi
        exit 0
        ;;
    
    restart)
        $0 stop
        sleep 1
        $0 start
        ;;

    status)
        if [ -f /var/run/${name}.pid ]; then
            PID=$(cat /var/run/${name}.pid)
            if kill -0 "$PID" 2>/dev/null; then
                echo "${name} is running (PID: $PID)"
                exit 0
            fi
        fi
        echo "${name} is not running"
        exit 1
        ;;
    
    *)
        echo "Usage: $0 [start|boot|stop|shutdown|restart|status]"
        exit 1
        ;;
esac
