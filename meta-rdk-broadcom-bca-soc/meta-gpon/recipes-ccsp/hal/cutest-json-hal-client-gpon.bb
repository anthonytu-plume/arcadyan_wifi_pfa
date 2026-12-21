#
# ============================================================================
# Copyright (c) 2021 Broadcom. All rights reserved.
# ============================================================================
#
SUMMARY = "This receipe provides cutest for JSON GPON HAL."
LICENSE = "CLOSED"

require recipes-ccsp/hal/hal_brcm_com.inc

DEPENDS += " json-hal-lib"
do_unpack[deptask] = "do_deploy"

FILESEXTRAPATHS:prepend := "${BCASDK_ROOT}/unittests:"
SRC_URI = "file://cutest_json_hal_client_gpon;"
SRC_URI += "file://autoconf;"

S = "${WORKDIR}/cutest_json_hal_client_gpon"

do_configure(){
    echo "Brcm's cutest configure with S as" ${S}
}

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

