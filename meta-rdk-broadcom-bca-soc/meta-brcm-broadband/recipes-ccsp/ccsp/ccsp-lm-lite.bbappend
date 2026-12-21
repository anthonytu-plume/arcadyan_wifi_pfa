require ccsp_common_brcm.inc
LDFLAGS:append = " -Wl,--no-as-needed"

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"
SRC_URI:append = " \
    file://0001-prints.patch; \
    file://0002-improper-socket-usage-fix.patch; \
"

