SUMMARY = "Broadcom BAS Client POWER"
SECTION = "apps"
LICENSE = "CLOSED"

inherit cmake
inherit autotools

PACKAGECONFIG ??= ""
PACKAGECONFIG:append = "${@bb.utils.contains('BRCM_WIFI_SUPPORT', 'y', ' wifi', '', d)}"
EXTRA_OECONF += "${@bb.utils.contains('BRCM_WIFI_SUPPORT', 'y', '--enable-wifi', '--disable-wifi', d)}"

# Additional dependency configuration
DEPENDS +=  "basd cjson libuv uriparser"
RDEPENDS:${PN} += "cjson libuv uriparser"

CFLAGS:append:brcm-pon = " -DBCM_PON"
CFLAGS:append:brcm-pon:brcm-rdpa = " -DBCM_PON_XRDP"
CFLAGS:append = " -DLINUX -DCHIP_${BRCM_CHIP} -DCONFIG_BCM9${BRCM_CHIP}  -Wall"
CFLAGS:append:aarch64 = " -Daarch64 -DKERNEL_64"

# This Python function runs when BitBake parses the recipe
python __anonymous () {
    wifi_support = d.getVar('BRCM_WIFI_SUPPORT')
    if wifi_support == 'y':
        d.appendVar('CFLAGS', ' -DBRCM_WLAN -DWIRELESS -DDSLCPE -DBCA_CPEROUTER -DBCA_HNDROUTER -DBCM_ROUTER')

        mbss_num = d.getVar('BRCM_DEFAULT_NUM_MBSS')
        if mbss_num is not None:
            d.appendVar('CFLAGS', ' -DWL_DEFAULT_NUM_SSID=' + mbss_num)
        else:
            bb.warn("BRCM_WIFI_SUPPORT is 'y' but BRCM_DEFAULT_NUM_MBSS is not set.")
}

# SRC_URI configuration
FILESEXTRAPATHS:prepend := "${RDK_ROOT_PATH}/${BCASDK_DIR}/userspace/private/apps/:"
S = "${WORKDIR}/bas_client_power"
SRC_URI += "file://bas_client_power;"
SRC_URI += "file://autoconf;"
SRC_URI += "file://basclient-power.service"

# Systemd service configuration
inherit systemd
SYSTEMD_SERVICE:${PN} = "basclient-power.service"
SYSTEMD_AUTO_ENABLE = "disable"

do_install:append() {
    install -d ${D}${systemd_unitdir}/system
    install -m 0644 ${WORKDIR}/basclient-power.service ${D}${systemd_unitdir}/system
}

# Task configuration
python do_unpack:append() {
    import os
    import shutil
    src_path = d.getVar('WORKDIR', True)+'/autoconf/'
    dest_path = d.getVar('S', True)
    for filename in os.listdir(src_path):
        shutil.copy(src_path+filename, dest_path)
    os.remove(dest_path+'/Makefile')
}

