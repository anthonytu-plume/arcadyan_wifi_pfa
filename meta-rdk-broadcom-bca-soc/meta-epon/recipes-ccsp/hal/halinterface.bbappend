##########################################################################
# Copyright (c) 2020 Broadcom
##########################################################################
FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"
SRC_URI += " \
    file://dpoe_hal.h \
"

do_install:append () {
        install -d ${D}/${includedir}/ccsp
        install -m 644 ${WORKDIR}/dpoe_hal.h ${D}/${includedir}/ccsp
}


FILES:${PN}:append = " ${includedir}/ccsp/dpoe_hal.h"
ALLOW_EMPTY_${PN} = "1"
