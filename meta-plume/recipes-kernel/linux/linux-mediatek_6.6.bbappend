FILESEXTRAPATHS:prepend := "${THISDIR}/linux-mediatek-6.6:"

SRC_URI:append = " \
    file://rdkb_cfg/plume_features.cfg \
    file://rdkb_cfg/traffic_control.cfg \
"

# CORE-2886: report switch MIB counters via mt7530 get_stats64
SRC_URI:append = " \
    file://CORE-2886-mt7530-get-stats64.patch \
"
