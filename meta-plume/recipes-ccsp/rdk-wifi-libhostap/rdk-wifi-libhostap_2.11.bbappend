FILESEXTRAPATHS:prepend := "${THISDIR}/files/2.11/${PATCH_SRC}:${THISDIR}/files/2.11:${THISDIR}/files:"

SRC_URI:append = " file://CORE-1067_crash_fix.patch"
SRC_URI:append = " file://CORE-2489-hostapd-bsta-disallow-status82-nr.patch;patchdir=source/hostap-2.11/"
SRC_URI:append = " file://CORE-2490-libhostap-hitless.patch;patchdir=source/hostap-2.11/"
SRC_URI:append = " file://rdk-wifi-libhostap-wps-support.patch"
SRC_URI:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'kernel6-6', 'file://fix-auth-timeout-completed-guard.patch;patchdir=source/hostap-2.11/', '', d)}"
SRC_URI:append_kernel6-6 = " file://banana-pi-sta-mlo-connection.patch "

EXTRA_OEMAKE:append = " \
    ${@bb.utils.contains('DISTRO_FEATURES', 'em_extender', bb.utils.contains('DISTRO_FEATURES', 'em_wps_support', ' UWM_EXT_WPS_SUPPORT=y', '', d), '', d)} \
    ${@bb.utils.contains('DISTRO_FEATURES', 'em_wps_support', ' WPS_NOTIFY_DISABLE=y', '', d)} \
"

do_configure:append() {
    echo "CONFIG_EAP_WSC=y" >> ${S}/source/hostap-${PV}/hostapd/.config
}
