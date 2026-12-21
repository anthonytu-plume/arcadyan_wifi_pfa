#
# ============================================================================
# Recipe for the Comcast EPON HAAL
# ============================================================================
#
SUMMARY = "This receipe provides EPON HAL."
LICENSE = "CLOSED"

require recipes-ccsp/hal/hal_brcm_com.inc

DEPENDS += "rdkb-halif-epon"
CFLAGS:append = " -I=${includedir}/epon "
do_unpack[deptask] = "do_deploy"

FILESEXTRAPATHS:prepend := "${THISDIR}/hal_epon:${BCASDK_ROOT}/userspace/private/libs/bcm_epon_hal:"

SRC_URI = "file://epon_hal.c;subdir=hal_epon;"
SRC_URI += "file://autoconf;"

S = "${WORKDIR}/hal_epon"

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

}
