# ============================================================================
# Copyright (c) 2021 Broadcom. All rights reserved.
# ============================================================================
#
SUMMARY = "This receipe provides JSON HAL Server Voice."
LICENSE = "CLOSED"

require recipes-ccsp/hal/hal_brcm_com.inc
DEPENDS += "json-hal-server-glue json-hal-lib"

FILESEXTRAPATHS:prepend := "${BCASDK_ROOT}/userspace/private/apps:"
SRC_URI = "file://json_hal_server_voice;"
SRC_URI += "file://autoconf;"

S = "${WORKDIR}/json_hal_server_voice"
SRCREV_FORMAT = "json_hal_server_voice"

inherit autotools
CFLAGS += "-ljson_hal_server -I${THISDIR}/../../../meta-brcm-broadband/recipes-kernel/linux/bcalinux-4.19/bcasdk/userspace/private/include"
python do_unpack:append() {
    import os
    import shutil
    src_path = d.getVar('WORKDIR', True)+'/autoconf/'
    dest_path = d.getVar('S', True)
    for filename in os.listdir(src_path):
        shutil.copy(src_path+filename, dest_path)
    for f in ('Makefile', 'autodetect', 'Bcmbuild.mk', 'Makefile.fullsrc'):
        p = os.path.join(dest_path, f)
        if os.path.exists(p):
            os.remove(p)
}

do_install:append () {
    install -d ${D}/etc/json_hal
    install ${S}/scripts/json_hal_server_voice_config.json ${D}/etc/json_hal
    install ${S}/scripts/telcovoice_hal_schema_v1.json ${D}/etc/json_hal
    install ${S}/scripts/telcovoice_hal_schema_v2.json ${D}/etc/json_hal
}

