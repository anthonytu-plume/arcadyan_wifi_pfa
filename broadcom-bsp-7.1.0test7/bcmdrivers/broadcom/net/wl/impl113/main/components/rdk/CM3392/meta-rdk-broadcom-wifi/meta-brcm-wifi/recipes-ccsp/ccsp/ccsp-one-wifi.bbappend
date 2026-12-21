#require ccsp_common_onewifi.inc
FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = " file://0001-fix-dfs-rfc-dml-parameters-not-updated-in-session.patch"
SRC_URI:append = " file://0002-onewifi-add-80211be-to-2g-default-radio-variant.patch"
SRC_URI:append = " file://0003-onewifi-fix-5h-band-160mhz-channel-defaults.patch"
SRC_URI:append = " file://0004-onewifi-call-wifi-setup-stop-for-graceful-shutdown.patch"
SRC_URI:append = " file://0005-onewifi-fix-lnf-radius-6g-security-mode.patch"
SRC_URI:append = " file://0006-disable-wl0.2-by-default.patch"

DEPENDS:append = "${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', ' rdk-wifi-hal rdk-wifi-libhostap broadcom-wifi ', '', d)}"

FILES:${PN}:append = " ${bindir}/wifi_events_consumer"

CFLAGS:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'CONFIG_IEEE80211BE', ' -DCONFIG_IEEE80211BE', '', d)}"

# Pin 2.4 GHz 802.11ax permanently ON. Without this, only the initial/default value is set
# true; the per-boot RFC/DML push of the cloud feature default (false) re-strips ax on every
# boot and factory reset (Device.WiFi.2G80211axEnable -> false), which also drops 'be' since
# EHT requires HE. ALWAYS_ENABLE_AX_2G forces the read true, re-asserts the DB each boot, and
# compiles out the setter so nothing can write false.
CFLAGS:append = " -DRDKB_ONE_WIFI_PROD"
