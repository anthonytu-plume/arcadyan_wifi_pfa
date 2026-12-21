EXTRA_OECONF_append = " --enable-ert --enable-platform"

SRC_URI_append = " ${CMF_GITHUB_ROOT}/tdk-broadband-raspberrypi;protocol=${CMF_GIT_PROTOCOL};branch=${CMF_GITHUB_MAIN_BRANCH};name=tdkbraspberrypi;destsuffix=git/platform/raspberrypi"
SRCREV_tdkbraspberrypi = "${AUTOREV}"
do_fetch[vardeps] += "SRCREV_tdkbraspberrypi"
SRCREV_FORMAT = "tdk_tdkbraspberrypi"

DEPENDS_append = " mesh-agent halinterface "

do_install_append () {
    install -d ${D}${tdkdir}
    install -d ${D}/etc
    install -p -m 755 ${S}/platform/raspberrypi/agent/scripts/*.sh ${D}${tdkdir}
    install -p -m 755 ${S}/platform/raspberrypi/agent/scripts/tdk_platform.properties ${D}/etc/
}

FILES_${PN} += "${prefix}/ccsp/"
FILES_${PN} += "/etc/*"
FILES_${PN} += "${tdkdir}/*"
