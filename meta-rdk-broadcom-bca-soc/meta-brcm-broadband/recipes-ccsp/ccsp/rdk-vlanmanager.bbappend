require ccsp_common_brcm.inc
EXTRA_OECONF:remove:kirkstone = " --with-ccsp-platform=bcm --with-ccsp-arch=arm "

DEPENDS += "bcm-userspace"

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"
SRC_URI:append = " \
    file://0001-brcm-to-use-lib-hal.patch \
    file://vlan_subif.c \
"

do_configure:prepend(){
    echo "Broadcom's utilities for sub-interfaces"
    cp -a ${S}/../vlan_subif.c ${S}/source/TR-181/middle_layer_src/vlan_eth_hal.c
}

CFLAGS:append = " -DVLAN_MANAGER_HAL_ENABLED \
"

LDFLAGS:append = " -lsecure_wrapper -lsys_util"
LDFLAGS:remove = " -ljson_hal_client"

LDFLAGS:append = " -lvlansubif-linux_std "


do_install:append(){
    mkdir -p ${D}/opt/secure
    echo "VlanManager" > ${D}/opt/secure/Blocklist_file.txt
}

FILES:${PN}:append = " \
    /opt/secure/Blocklist_file.txt \
"
