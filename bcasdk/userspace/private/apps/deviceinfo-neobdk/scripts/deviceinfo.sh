#!/bin/sh

. /etc/init.d/startup_ctl.sh 2>/dev/null || true

name="deviceinfo"

case "$1" in
    start|boot)
        echo "Starting ${name}..."
        ${name} -D
        exit 0
        ;;
    stop|shutdown)
        echo "Stopping ${name}..."
        if [ -f /var/run/${name}.pid ]; then
            kill "$(cat /var/run/${name}.pid)"
        else
            killall "${name}" 2>/dev/null || true
        fi
        exit 0
        ;;
    restart)
        "$0" stop
        sleep 1
        "$0" start
        ;;
    *)
        echo "Usage: $0 [start|boot|stop|shutdown|restart]"
        exit 1
        ;;
esac
