#!/bin/sh

. /etc/init.d/startup_ctl.sh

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
      || { echo "no wlan adapter is found, wifi_md not started."; return 1; }
}

# Wait for tr181-wifi to register its WiFi object on UBUS (NEOBDK only).
# tr181-wifi runs at the same S75 priority and daemonizes immediately,
# but the UBUS registration only completes after its entry-point finishes.
# Without this check, wifi_md/wlssk queries WiFi.RadioNumberOfEntries
# before the object exists, causing a flood of error messages.
# On BDK builds tr181-wifi is not installed, so skip the wait.
is_tr181_wifi_ready()
{
   if [ ! -f /etc/init.d/tr181-wifi ]; then
      return 0
   fi

   j=0
   max_wait=600
   while [ $j -lt $max_wait ]; do
      if ubus list WiFi 2>/dev/null | grep -q '^WiFi$'; then
         echo "tr181-wifi UBUS object is ready"
         return 0
      fi
      usleep 100000
      let j+=1
   done
   echo "ERR: Waiting for tr181-wifi UBUS object, timeout after ${max_wait}00ms!"
   return 1
}

case "$1" in
	start)
		start_up wifi_md
		(
		  trap_err
		  is_wlDriver_ready
		  is_wlAdapter_present || { start_done; exit 0; }
		  is_tr181_wifi_ready || { start_done; exit 1; }
		  echo "Starting wifi_md [stage 2] ..."
		  /bin/wifi_md
		  start_done
		  exit 0
		)&
		;;

	stop)
		echo "Stopping wifi_md..."
		is_wlAdapter_present || exit 0
		/bin/send_cms_msg -r -t 1000 -c wifi 0x1000080D 1005
		exit 0
		;;

	*)
		echo "$0: unrecognized option $1"
		exit 1
		;;

esac

