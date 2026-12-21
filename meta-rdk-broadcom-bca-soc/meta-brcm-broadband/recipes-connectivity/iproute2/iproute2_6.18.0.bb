require iproute2.inc

SRC_URI = "${KERNELORG_MIRROR}/linux/utils/net/${BPN}/${BP}.tar.xz \
           file://iproute2-6.18.0.patch \
          "
SRC_URI[md5sum] = "9e3f70620db43fe0ecab29b36a47914d"
SRC_URI[sha256sum] = "6ba520e1975e4c50dc931eeae91ea37c198b8a173744885f8895b84325f9d456"

CFLAGS:append = " ${@bb.utils.contains('BRCM_DRIVER_TC', 'y', " -DCONFIG_BCM_TC","",d)} "
# CFLAGS are computed in Makefile and reference CCOPTS
#
EXTRA_OEMAKE:append = " CCOPTS='${CFLAGS}'"
do_install:append () {
    # To fix do_package issue
    rm -rf ${D}/usr/lib
}
