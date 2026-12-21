#!/bin/sh

. /etc/init.d/startup_ctl.sh

name="tr181-wifi"

# Check/Wait wlan driver loading done
is_wlDriver_ready()
{
   j=0
   while true; do
      if [ -f /tmp/.brcm_bcacpe_wifi -o -f /tmp/.brcm_skip_bcacpe_wifi ]; then
         break
      elif [ $j -gt 3000 ]; then
         echo "ERR: Waiting for wlan driver ready, timeout!"
         exit 1
      else
         usleep 100000
      fi
      let j+=1
   done
}

# Check if wlan adapter is present
# return: 0: succ(present), 1: (fail)not present
is_wlAdapter_present()
{
   grep -q -e '^\s*wl[0-9]' /proc/net/dev \
      && { echo "found at least one wlan adapter"; return 0; } \
      || { echo "no wlan adapter is found, tr181-wifi not started."; return 1; }
}

case "$1" in
    start|boot)
        echo "Starting ${name}..."
        is_wlDriver_ready
        is_wlAdapter_present || { echo "${name} not started due to no wlan adapter."; exit 0; }
        ${name} -D
        exit 0
        ;;
    
    stop|shutdown)
        echo "Stopping ${name}..."
        is_wlAdapter_present || exit 0
        if [ -f /var/run/${name}.pid ]; then
            kill `cat /var/run/${name}.pid`
        else
            killall ${name}
        fi
        exit 0
        ;;
    
    restart)
        $0 stop
        sleep 1
        $0 start
        ;;
    
    *)
        echo "Usage: $0 [start|boot|stop|shutdown|restart]"
        exit 1
        ;;
esac