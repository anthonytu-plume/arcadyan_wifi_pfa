FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

# SWRDKB-1359: [RDKM][3390] Add new meta-rdk-broadcom-wifi layer.
SRC_URI += "file://brcmwifiinitialized.path"
SRC_URI += " ${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', 'file://onewifibrcmwifiinitialized.path', '', d)}"
WIFI_DRIVER_READY_PATH_UNIT="${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', 'onewifibrcmwifiinitialized.path', 'brcmwifiinitialized.path', d)}"

SYSTEMD_SERVICE_${PN}_remove = "checkrpiwifisupport.path"

SYSTEMD_SERVICE_${PN} += "${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', 'onewifi.service ', 'ccspwifiagent.service', d)}"

do_install:append:class-target () {
    DISTRO_OneWiFi_ENABLED="${@bb.utils.contains('DISTRO_FEATURES','OneWifi','true','false',d)}"
    if [ $DISTRO_OneWiFi_ENABLED = 'true' ]; then
        install -D -m 0644 ${S}/systemd_units/onewifi.service ${D}${systemd_unitdir}/system/onewifi.service
    fi
}
