FILESEXTRAPATHS:prepend := "${THISDIR}/:"

PATCHTOOL = "git"

SRC_URI:append = " \
    file://0001-brcm-allow-http-url.patch \
"
CFLAGS:append = " -D_PLATFORM_BCM_BROADBAND_ "
