#
# ============================================================================
# Copyright (c) 2020 Broadcom. All rights reserved.
# ============================================================================
#
SUMMARY = "This receipe provides cutest for platform HAL."
LICENSE = "CLOSED"

require hal_brcm_com.inc
DEPENDS += "hal-platform-generic rdkb-halif-platform"

FILESEXTRAPATHS:prepend := "${BCASDK_ROOT}/unittests:"
SRC_URI = "file://cutest_platform_hal;"
SRC_URI += "file://autoconf;"

S = "${WORKDIR}/cutest_platform_hal"

inherit autotools
python do_unpack:append() {
    import os
    import shutil
    src_path = d.getVar('WORKDIR', True)+'/autoconf/'
    dest_path = d.getVar('S', True)
    for filename in os.listdir(src_path):
        shutil.copy(src_path+filename, dest_path)
    os.remove(dest_path+'/Makefile')
}
