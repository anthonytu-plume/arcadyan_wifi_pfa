FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = "${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', ' file://MLO_Correct_PerStaProfile_rx_link_id_new.patch','', d)}"
SRC_URI:append = "${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', ' file://hostapd_assocresp_PerSta_fix_2.patch','', d)}"
SRC_URI:append = "${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', ' file://ext_mld_cap_2_11.patch','', d)}"
SRC_URI:append = "${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', ' file://BCAWLAN-294172_rdk-wifi-libhostap.patch','', d)}"

CFLAGS_append = "${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', ' -DCONFIG_DRIVER_BRCM -DCONFIG_DRIVER_BRCM_MAP ', '', d)}"
