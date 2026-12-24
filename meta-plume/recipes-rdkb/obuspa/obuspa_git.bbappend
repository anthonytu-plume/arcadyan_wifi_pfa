FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

#PACKAGECONFIG = "bulkdata coap mqtt stomp uds websockets"

# CORE-1987: obuspa preferred an unreachable IPv4 broker address on IPv6-only
# uplinks; base IP family support on the default route instead.
SRC_URI += "file://0002-CORE-1987-base-ip-family-support-on-default-route.patch"
