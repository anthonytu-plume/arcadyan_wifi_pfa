SUMMARY = "PFA - Plume Firmware Agent Profiles"
DESCRIPTION = "Plume Firmware Agent profile-dependent components"
HOMEPAGE = "https://github.com/plume-design/device-pfa-profiles"
LICENSE = "BSD-3-Clause"
LIC_FILES_CHKSUM = "file://LICENSE;md5=3c7c2594a24927516ac889617680d91d"

SRC_URI = "git://git@github.com/plume-design/device-pfa-profiles.git;protocol=ssh;branch=master"
SRCREV = "c0a2a80535caf92950cc87bc2ec79c1e0d7aedca"

S = "${WORKDIR}/git"

inherit meson pkgconfig systemd

DEPENDS = "systemd"

EXTRA_OEMESON = "-Dtarget=rdkb -Dprofile=${PFA_PROFILE}"

def parse_pfa_profile(d):
    parts = (d.getVar('PFA_PROFILE') or '').split('-')
    return (parts + ['', '', ''])[:3]

PFA_PROFILE_NAME    = "${@parse_pfa_profile(d)[0]}"
PFA_PROFILE_TYPE    = "${@parse_pfa_profile(d)[1]}"
PFA_PROFILE_BACKEND = "${@parse_pfa_profile(d)[2]}"

SYSTEMD_SERVICE:${PN} = "${@'pfa_management_access.service' if d.getVar('PFA_PROFILE_TYPE') == 'development' else ''}"
SYSTEMD_AUTO_ENABLE = "enable"

FILES:${PN} = "\
    ${bindir}/* \
    ${sysconfdir}/config/pfa/ \
    ${systemd_system_unitdir}/* \
"

FILES:${PN}-dbg = "\
    ${bindir}/.debug \
    ${prefix}/src/debug \
"
