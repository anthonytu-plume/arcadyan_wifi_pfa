LDFLAGS:append = " -Wl,--no-as-needed -lm -llog4c -lrdkloggers"
inherit coverity

SRC_URI:append = " \
        ${CMF_GIT_ROOT}/rdk/devices/raspberrypi/webpa-client;protocol=${CMF_GIT_PROTOCOL};branch=${CMF_GIT_BRANCH};destsuffix=git/devices;name=rdkbbpi \
"
SRCREV_rdkbbpi = "${AUTOREV}"
do_fetch[vardeps] += "SRCREV_rdkbbpi"
SRCREV_FORMAT .= "_rdkbbpi"

do_install:append () {
    install -d ${D}${base_libdir_native}/rdk
    install -m 0755 ${S}/devices/broadband/parodus/scripts/parodus_start.sh ${D}${base_libdir_native}/rdk
    sed -i "s/eth0/lan0/g" ${D}${base_libdir_native}/rdk/parodus_start.sh
}

FILES:${PN}:append = " \
     ${base_libdir_native}/rdk/* \
"
