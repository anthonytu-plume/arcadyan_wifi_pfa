SUMMARY = "PFA - Plume Firmware Agent Bootstrap"
DESCRIPTION = "Plume Firmware Agent bootstrap certificates"
HOMEPAGE = "https://github.com/plume-design/device-pfa-bootstrap"
LICENSE = "CLOSED"

SRC_URI = "git://git@github.com/plume-design/device-pfa-bootstrap.git;protocol=ssh;branch=master"
SRCREV = "e1eb31edacd0352683317944ba8f401f281a0c74"

S = "${WORKDIR}/git"

inherit meson pkgconfig

PFA_PROFILE ?= "production"

EXTRA_OEMESON = "-Dtarget=rdkb -Dprofile=${PFA_PROFILE}"

do_install:append () {
    install -d ${D}${sysconfdir}/usp-pa
    cp -r ${D}/cert/. ${D}${sysconfdir}/usp-pa/
    rm -rf ${D}/cert
}

FILES:${PN} = "\
    ${sysconfdir}/usp-pa/ \
    ${sysconfdir}/config/pfa/ \
"

FILES:${PN}-dbg = "\
    ${bindir}/.debug \
    ${prefix}/src/debug \
"
