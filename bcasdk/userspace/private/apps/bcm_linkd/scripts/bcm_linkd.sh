#!/bin/sh
#
# bcm_linkd - Broadcom Link Event Daemon init script
#
case "$1" in
    start)
        if killall -0 bcm_linkd 2>/dev/null; then
            echo "bcm_linkd is already running"
        else
            echo "Starting bcm_linkd..."
            /bin/bcm_linkd &
        fi
        ;;
    stop)
        echo "Stopping bcm_linkd..."
        killall bcm_linkd 2>/dev/null || echo "bcm_linkd was not running"
        ;;
    restart)
        $0 stop
        sleep 1
        $0 start
        ;;
    reload)
        echo "Reloading bcm_linkd configuration..."
        killall -HUP bcm_linkd 2>/dev/null || echo "bcm_linkd is not running"
        ;;
    *)
        echo "Usage: $0 {start|stop|restart|reload}"
        exit 1
        ;;
esac