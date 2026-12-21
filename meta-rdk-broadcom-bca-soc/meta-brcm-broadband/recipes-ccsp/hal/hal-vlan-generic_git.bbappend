require hal_brcm_com.inc

FILESEXTRAPATHS:prepend := "${THISDIR}/hal-vlan-generic:${BCASDK_ROOT}/packages/common/RDK:"
SRC_URI += "file://bcm_vlan_hal; \
            file://Makefile.am.patch; \
            "
do_configure:prepend(){
    rm ${S}/vlan_hal.c
    echo "Brcm's hal configure with S as" ${S}
    ln -sf ${S}/../../../bcm_vlan_hal/vlan_hal.c ${S}/vlan_hal.c
}

