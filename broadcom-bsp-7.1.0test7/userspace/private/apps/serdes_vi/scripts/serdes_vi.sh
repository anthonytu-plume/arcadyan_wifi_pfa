#!/bin/sh

case "$1" in
	start)
		if [ -f /bin/serdes_vi ]; then
			# Check if already running
			if pidof serdes_vi > /dev/null 2>&1; then
				echo "serdes_vi is already running"
			else
				echo "Starting serdes_vi daemon..."
				# Run in background as daemon, log to /var/log/serdes_vi.log
				/bin/serdes_vi >> /var/log/serdes_vi.log &
			fi
		fi
		exit 0
		;;

	stop)
		echo "Stopping serdes_vi daemon..."
		killall serdes_vi 2>/dev/null
		exit 0
		;;

	restart)
		$0 stop
		sleep 1
		$0 start
		exit 0
		;;

	status)
		if pidof serdes_vi > /dev/null 2>&1; then
			echo "serdes_vi is running (PID: $(pidof serdes_vi))"
			exit 0
		else
			echo "serdes_vi is not running"
			exit 1
		fi
		;;

	*)
		echo "Usage: $0 {start|stop|restart|status}"
		exit 1
		;;

esac

