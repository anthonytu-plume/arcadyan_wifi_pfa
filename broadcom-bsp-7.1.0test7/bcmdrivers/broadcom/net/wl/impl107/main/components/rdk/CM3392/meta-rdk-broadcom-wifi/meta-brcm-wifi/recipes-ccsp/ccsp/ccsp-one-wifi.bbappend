#require ccsp_common_onewifi.inc
FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

DEPENDS:append = "${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', ' rdk-wifi-hal rdk-wifi-libhostap broadcom-wifi ', '', d)}"

FILES:${PN}:append = " ${bindir}/wifi_events_consumer"

CFLAGS:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'CONFIG_IEEE80211BE', ' -DCONFIG_IEEE80211BE', '', d)}"
