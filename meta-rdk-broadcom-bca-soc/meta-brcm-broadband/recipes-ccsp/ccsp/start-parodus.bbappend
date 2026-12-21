require ccsp_common_brcm.inc

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"
SRC_URI:append = " \
    file://start_parodus.patch; \
"
