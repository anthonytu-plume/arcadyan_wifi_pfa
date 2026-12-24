# CORE-1987: Fix obuspa WSS (WebSocket MTP) on IPv6-only uplinks.
#
# libwebsockets is only linked by obuspa on this image, and its WSS client
# needs neither IPv6 disabled nor LWS route monitoring. Two build defects
# broke WSS on an IPv6-only uplink:
#
#   1. The default PACKAGECONFIG omits "ipv6", so libwebsockets is built with
#      LWS_IPV6=OFF and cannot open an IPv6 socket. On an IPv6-only uplink the
#      WSS client fails in lws_client_connect_via_info(). Enable IPv6.
#
#   2. With the netlink/route subsystem enabled, a router's kernel routing
#      table fills LWS's 8-bit route uidx space, tripping assert(0) in
#      _lws_route_get_uidx() (core-net/route.c) and aborting obuspa (SIGABRT).
#      Disable it; obuspa's client does not need LWS route monitoring.
#
# MQTT and STOMP were unaffected because they use obuspa's own socket code.

PACKAGECONFIG:append = " ipv6"
EXTRA_OECMAKE:append = " -DLWS_WITH_NETLINK=OFF"
