# ============================================================================
# Copyright (c) 2021 Broadcom. All rights reserved.
# ============================================================================
#
SUMMARY = "This receipe provides JSON HAL Server GPON."
LICENSE = "CLOSED"

require recipes-ccsp/hal/hal_brcm_com.inc
DEPENDS += "json-hal-server-glue json-hal-lib"

FILESEXTRAPATHS:prepend := "${BCASDK_ROOT}/userspace/private/apps:"
SRC_URI = "file://json_hal_server_gpon;"
SRC_URI += "file://autoconf;"

S = "${WORKDIR}/json_hal_server_gpon"
SRCREV_FORMAT = "json_hal_server_gpon"

inherit autotools
python do_unpack:append() {
    import os
    import shutil
    src_path = d.getVar('WORKDIR', True)+'/autoconf/'
    dest_path = d.getVar('S', True)
    for filename in os.listdir(src_path):
        shutil.copy(src_path+filename, dest_path)
    os.remove(dest_path+'/Makefile')
    os.remove(dest_path+'/autodetect')
    os.remove(dest_path+'/Bcmbuild.mk')
    os.remove(dest_path+'/Makefile.fullsrc')
}

