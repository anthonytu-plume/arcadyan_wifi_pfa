require ccsp_common_brcm.inc
EXTRA_OECONF:remove:kirkstone = " --with-ccsp-platform=bcm --with-ccsp-arch=arm "

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"
SRC_URI:append = " \
    file://0001-fix-bridge-mode-get.patch \
    file://0002-fix-ipv6-ready-and-rs-busyloop.patch \
"

RDEPENDS:${PN} += "ndisc6-rdisc6"

