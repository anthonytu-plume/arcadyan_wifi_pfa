SUMMARY = "Broadcom BAS Client RDPA"
SECTION = "apps"
LICENSE = "CLOSED"

inherit autotools

# Additional dependency configuration
DEPENDS +=  "basd cjson libuv uriparser"
RDEPENDS:${PN} += "cjson libuv uriparser"
CFLAGS:append:brcm-pon = " -DBCM_PON"
CFLAGS:append:brcm-pon:brcm-rdpa = " -DBCM_PON_XRDP"
CFLAGS:append = " -DLINUX -DCHIP_${BRCM_CHIP} -DCONFIG_BCM9${BRCM_CHIP}  -Wall"
# from make.common
CFLAGS:append = "${@bb.utils.contains('PROFILE_ARCH', 'aarch64', ' -Daarch64', '', d)}"
CFLAGS:append = "${@bb.utils.contains('PROFILE_KARCH', 'aarch64', ' -DKERNEL_64', '', d)}"

# SRC_URI configuration
FILESEXTRAPATHS:prepend := "${@'${RDK_ROOT_PATH}/${BCASDK_DIR}/userspace/private/apps:' + \
                            '${RDK_ROOT_PATH}/${BCASDK_DIR}/rdp/projects/${RDP_PROJECT}:'}"
S = "${WORKDIR}/bas_client_rdpa"
SRC_URI += "file://bas_client_rdpa;"
SRC_URI += "file://make.proj_flags;"
SRC_URI += "file://autoconf;"
SRC_URI += "file://basclient-rdpa.service"

# Systemd service configuration
inherit systemd
SYSTEMD_SERVICE:${PN} = "basclient-rdpa.service"
SYSTEMD_AUTO_ENABLE = "disable"

do_install:append() {
    install -d ${D}${systemd_unitdir}/system
    install -m 0644 ${WORKDIR}/basclient-rdpa.service ${D}${systemd_unitdir}/system
}

# Task configuration
python do_unpack:append() {
    import os
    import shutil

    workdir = d.getVar('WORKDIR')
    s_dir = d.getVar('S')

    # Handle autoconf files
    src_path = os.path.join(workdir, 'autoconf')
    if os.path.exists(src_path):
        for filename in os.listdir(src_path):
            shutil.copy(os.path.join(src_path, filename), s_dir)

    # Remove original Makefile if it exists
    makefile_path = os.path.join(s_dir, 'Makefile')
    if os.path.exists(makefile_path):
        os.remove(makefile_path)
}

