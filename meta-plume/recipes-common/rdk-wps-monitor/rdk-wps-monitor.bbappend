# Banana Pi R4: extender WPS uses station AccessPoint.16
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI += "file://0001-WPS-button-extender-station-interface.patch"

CFLAGS:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'em_extender', ' -DCONFIG_EXTENDER', '', d)}"
