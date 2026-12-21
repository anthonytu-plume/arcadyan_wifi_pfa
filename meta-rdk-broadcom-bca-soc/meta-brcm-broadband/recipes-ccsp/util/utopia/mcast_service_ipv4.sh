#!/bin/sh
#######################################################################
#   Copyright [2022] [Broadcom]
#######################################################################
source /etc/utopia/mcast/mcast_service.inc

WAN_IPV4_CONN_STATE=`sysevent get ipv4_connection_state`
case "$WAN_IPV4_CONN_STATE" in
   up)
     mcast_service_start ipv4
      ;;
   down)
     mcast_service_stop ipv4
      ;;
esac
