# meta-plume override for the upstream ccsp-dhcp-mgr (CcspDHCPMgr) recipe.
#
# Source policy: build directly off the upstream dhcp-manager clone pulled
# by the base recipe. Every Plume change is carried as a quilt patch in
# this layer's files/ folder, named CORE-<id>-<slug>.patch.

FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# CORE-2221: Interface path, DUID-LL, pool Status, Client.Stats, hexBinary Values.
#SRC_URI:append = " file://CORE-2221-dhcp-mgr-tr181.patch"
# CORE-2854: load the DHCPv6 client Disabled so WAN manager's enable starts dibbler.
#SRC_URI:append = " file://CORE-2854-dhcpv6-client-start.patch"
