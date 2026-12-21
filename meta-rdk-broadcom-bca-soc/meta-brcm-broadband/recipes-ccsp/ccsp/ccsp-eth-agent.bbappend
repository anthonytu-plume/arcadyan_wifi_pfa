require ccsp_common_brcm.inc
FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"
SRC_URI:append = " \
    file://0001-to-start-interface-as-wan.patch; \
    file://0002-adjust-hal-init-sequence.patch; \
    file://0004-to-support-8-ethernet-ports.patch; \
    file://0005-to-use-different-vlan-instance-id.patch; \
    file://0006-fix-the-link-error.patch; \
"
