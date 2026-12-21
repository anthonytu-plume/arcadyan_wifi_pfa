inherit coverity
FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

DEPENDS_remove = "mountutils"

DEPENDS_append += " ${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', ' broadcom-wifi', '', d)}"
ONEWIFI_CONFIG_FLAGS_BROADCOM_remove = "-DTCXB7_PORT"
CFLAGS_append = " ${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', ' -DRDKB_ONE_WIFI_PROD -DRDKB_ONE_WIFI_3_RADIO_SUPPORT ', '', d)}"
EXTRA_OECONF_append = " ${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', '  RDKB_ONE_WIFI_PROD=true RDKB_ONE_WIFI_3_RADIO_SUPPORT=true ', '', d)}"

ONEWIFI_CONFIG_FLAGS_BROADCOM = " \
    -DCONFIG_DRIVER_BRCM \
    -DCONFIG_DRIVER_BRCM_MAP \
    -DCONFIG_HW_CAPABILITIES \
    -DCONFIG_OWE \
    -DCONFIG_MLO \
    -D_64BIT_ARCH_SUPPORT_ \
    -I${PKG_CONFIG_SYSROOT_DIR}/usr/include/wifi \
"
CFLAGS_append = " ${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', '${ONEWIFI_CONFIG_FLAGS_BROADCOM}', '', d)}"

SRC_URI += "file://rdk-wifi-hal-changes.patch;patchdir=.."
SRC_URI += "file://NetXL_in_OneWifi.patch;patchdir=.."
SRC_URI += "file://wifi_hal_nl80211.c.patch;patchdir=.."
SRC_URI += "file://wifi_hal_nl80211_utils.c.patch;patchdir=.."
