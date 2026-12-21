FILESEXTRAPATHS_prepend := "${THISDIR}/${PN}:"

# SWRDKB-1359: [RDKM][3390] Add new meta-rdk-broadcom-wifi layer.
SRC_URI += "file://brcmwifiinitialized.path"
SRC_URI += " ${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', 'file://onewifibrcmwifiinitialized.path', '', d)}"
WIFI_DRIVER_READY_PATH_UNIT="${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', 'onewifibrcmwifiinitialized.path', 'brcmwifiinitialized.path', d)}"

