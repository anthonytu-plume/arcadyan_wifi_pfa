#!/bin/sh
#######################################################################
#   Copyright [2022] [Broadcom]
#######################################################################
source /etc/utopia/mcast/mcast_service.inc

WAN_IPV6_CONN_STATE=`sysevent get ipv6_connection_state`
case "$WAN_IPV6_CONN_STATE" in
   up)
     mcast_service_start ipv6
      ;;
   down)
     mcast_service_stop ipv6
      ;;
esac
