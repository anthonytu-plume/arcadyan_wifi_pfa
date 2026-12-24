FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# CORE-2886: platform-specific Ethernet interface table (lan1-lan3,
# erouter0, lbr0) with Linux-API stats backed by the mt7530 get_stats64
# kernel patch.
#
# CORE-2909: take Ethernet.Interface Status from the kernel RFC 2863
# operational state instead of the administrative (IFF_UP) state.
SRC_URI:append = " \
    file://CORE-2886-ethagent-static-eth-table.patch \
    file://CORE-2909-ethagent-link-status.patch \
"
