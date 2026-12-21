#
# ============================================================================
# Copyright (c) 2026 Broadcom. All rights reserved.
# ============================================================================
#
SUMMARY = "This receipe provides cutest for EPON HAL."
LICENSE = "CLOSED"

DEPENDS += "hal-platform-generic hal-epon rdkb-halif-epon"
CFLAGS:append = " -I=${includedir}/epon "

require recipes-ccsp/hal/hal_brcm_com.inc

INSANE_SKIP_${PN} = "ldflags"
FILESEXTRAPATHS_prepend := "${BCASDK_ROOT}/unittests:"
SRC_URI = "file://cutest_epon_hal;"
SRC_URI += "file://autoconf;"

S = "${WORKDIR}/cutest_epon_hal"

do_configure(){
    echo "Brcm's cutest configure with S as" ${S}
}

inherit autotools
python do_unpack_append() {
    import os
    import shutil
    src_path = d.getVar('WORKDIR', True)+'/autoconf/'
    dest_path = d.getVar('S', True)
    for filename in os.listdir(src_path):
        shutil.copy(src_path+filename, dest_path)
    os.remove(dest_path+'/Makefile')

}

