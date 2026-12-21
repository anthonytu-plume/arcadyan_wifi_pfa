SUMMARY = "Broadcom BAS Client EPON"
SECTION = "apps"
LICENSE = "CLOSED"

inherit cmake
inherit autotools

# Additional dependency configuration
DEPENDS +=  "basd cjson libuv uriparser"
RDEPENDS:${PN} += "cjson libuv uriparser"

CFLAGS:append:brcm-pon = " -DBCM_PON"
CFLAGS:append:brcm-pon:brcm-rdpa = " -DBCM_PON_XRDP -DCONFIG_EPON_10G_SUPPORT"
CFLAGS:append = " -DLINUX -DCHIP_${BRCM_CHIP} -DCONFIG_BCM9${BRCM_CHIP}  -Wall"
CFLAGS:append:aarch64 = " -Daarch64 -DKERNEL_64"


# SRC_URI configuration
FILESEXTRAPATHS:prepend := "${RDK_ROOT_PATH}/${BCASDK_DIR}/userspace/private/apps/:"
S = "${WORKDIR}/bas_client_epon"
SRC_URI += "file://bas_client_epon;"
SRC_URI += "file://autoconf;"
SRC_URI += "file://basclient-epon.service"

# Systemd service configuration
inherit systemd
SYSTEMD_SERVICE:${PN} = "basclient-epon.service"
SYSTEMD_AUTO_ENABLE = "disable"

do_install:append() {
    install -d ${D}${systemd_unitdir}/system
    install -m 0644 ${WORKDIR}/basclient-epon.service ${D}${systemd_unitdir}/system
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

