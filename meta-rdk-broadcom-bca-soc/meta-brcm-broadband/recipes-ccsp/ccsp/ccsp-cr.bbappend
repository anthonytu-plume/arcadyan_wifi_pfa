require ccsp_common_brcm.inc

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = " \
    file://cr-deviceprofile_brcm.xml \
"

do_install:append() {
    # Config files and scripts
    install -m 644 ${WORKDIR}/cr-deviceprofile_brcm.xml ${D}/usr/ccsp/cr-ethwan-deviceprofile.xml
}
