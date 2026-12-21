SRC_URI:append = " \
    ${CMF_GIT_ROOT}/rdk/devices/raspberrypi/webpa-client;protocol=${CMF_GIT_PROTOCOL};branch=${CMF_GIT_BRANCH};destsuffix=git/devices;name=rdkbrpi \
"
SRCREV_rdkbrpi = "${AUTOREV}"

do_fetch[vardeps] += "SRCREV_rdkbrpi"
SRCREV_FORMAT .= "_rdkbrpi"

inherit systemd coverity

EXTRA_OECMAKE += "-DBUILD_RASPBERRYPI=ON "

do_install:append:broadband () {
    install -d ${D}${systemd_unitdir}/system
    install -d ${D}${base_libdir_native}/rdk
    install -m 0644 ${S}/devices/broadband/parodus2ccsp/systemd/webpabroadband.service ${D}${systemd_unitdir}/system
    install -m 0755 ${S}/devices/broadband/parodus2ccsp/scripts/webpa_pre_setup.sh ${D}${base_libdir_native}/rdk
}

SYSTEMD_SERVICE:${PN}:append = " webpabroadband.service"

FILES:${PN}:append = " \
     ${systemd_unitdir}/system/webpabroadband.service \
     ${base_libdir_native}/rdk/* \
     "
