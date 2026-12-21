require ccsp_common_brcm.inc

DEPENDS:append = " libev"

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"
SRC_URI:append = " \
    file://cosa_adv_security_internal.patch; \
"
