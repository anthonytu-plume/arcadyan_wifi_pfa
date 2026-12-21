SUMMARY = "Broadcom BAS Client GPON"
SECTION = "apps"
LICENSE = "CLOSED"

inherit cmake
inherit autotools

# Additional dependency configuration
DEPENDS +=  "basd cjson libuv uriparser"
RDEPENDS:${PN} += "cjson libuv uriparser"

CFLAGS += "-DBRCM_OMCI -DBUILD_BCMIPC -DCONFIG_BCM_MAX_GEM_PORTS=${BCM_MAX_GEM_PORTS}"

# SRC_URI configuration
FILESEXTRAPATHS:prepend := "${RDK_ROOT_PATH}/${BCASDK_DIR}/userspace/private/apps/:"
S = "${WORKDIR}/bas_client_gpon"
SRC_URI += "file://bas_client_gpon;"
SRC_URI += "file://autoconf;"
SRC_URI += "file://basclient-gpon.service"

# Systemd service configuration
inherit systemd
SYSTEMD_SERVICE:${PN} = "basclient-gpon.service"
SYSTEMD_AUTO_ENABLE = "disable"

do_install:append() {
    install -d ${D}${systemd_unitdir}/system
    install -m 0644 ${WORKDIR}/basclient-gpon.service ${D}${systemd_unitdir}/system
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

