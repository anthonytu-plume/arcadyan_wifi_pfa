EXTRA_OECONF:append = " --enable-ert --enable-platform"

FILESEXTRAPATHS:prepend := "${THISDIR}:"

SRC_URI:append = " \
   ${CMF_GIT_ROOT}/rdkb/devices/raspberrypi/tdkb;protocol=${CMF_GIT_PROTOCOL};branch=${CMF_GIT_BRANCH};destsuffix=git/platform/raspberrypi;name=tdkbraspberrypi \
   file://broadcom \
   file://platform_stub_hal.patch \
   file://0001-add-ifaddr-null-check.patch \
   file://0002-run-tdk-in-the-old-way.patch \
"
SRC_URI:append = "${@bb.utils.contains('BRCM_VOICE_ENABLE', 'n', ' file://tdk-non-mta.patch', '', d)}"
SRCREV_tdkbraspberrypi = "${AUTOREV}"
do_fetch[vardeps] += "SRCREV_tdkbraspberrypi"
SRCREV_FORMAT = "tdk_tdkbraspberrypi"

# voice disabled - remove MTA related compilation
DEPENDS:remove = "${@bb.utils.contains('BRCM_VOICE_ENABLE', 'n', 'ccsp-mta-agent', '', d)}"

do_install:append () {
    install -d ${D}${tdkdir}
    install -d ${D}/etc
    install -p -m 755 ${S}/platform/raspberrypi/agent/scripts/*.sh ${D}${tdkdir}
    install -p -m 755 ${S}/../broadcom/tdk_platform.properties ${D}/etc/
}

FILES:${PN} += "${prefix}/ccsp/"
FILES:${PN} += "/etc/*"
FILES:${PN} += "${tdkdir}/*"
