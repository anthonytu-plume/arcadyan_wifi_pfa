#
# ============================================================================
# Copyright (c) 2025 Broadcom. All rights reserved.
# ============================================================================
#
SUMMARY = "This receipe provides cutest for vlan HAL."
LICENSE = "CLOSED"

require hal_brcm_com.inc

DEPENDS += " hal-vlan-generic rdkb-halif-vlan "

FILESEXTRAPATHS:prepend := "${BCASDK_ROOT}/unittests:"
SRC_URI = "file://cutest_vlan_hal;"
SRC_URI += "file://autoconf;"

S = "${WORKDIR}/cutest_vlan_hal"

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
