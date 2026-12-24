SUMMARY = "PFA - Plume Firmware Agent"
DESCRIPTION = "Plume Firmware Agent service"
HOMEPAGE = "https://github.com/plume-design/device-pfa"
LICENSE = "MIT"
LIC_FILES_CHKSUM = "file://LICENSE;md5=44cc95404e858eec02c04d1ba8ac428b"

SRC_URI = "git://git@github.com/plume-design/device-pfa.git;protocol=ssh;branch=master"
SRCREV = "b9bfa6641aeb2c8aaa742383274795777c09cdef"

S = "${WORKDIR}/git"

inherit meson pkgconfig systemd

# FSM runs in the LCM container by default. Add "fsm" to PACKAGECONFIG to
# run it on the host instead, e.g. in local.conf:
#   PACKAGECONFIG:append:pn-plume-pfa = " fsm"
# Do not deploy the LCM FLA container on such an image.
PACKAGECONFIG ??= ""
PACKAGECONFIG[fsm] = "-Dinstall_fsm=true,,,iproute2 iproute2-tc iptables-modules"

SYSTEMD_SERVICE:${PN} = "${@bb.utils.contains('PACKAGECONFIG', 'fsm', 'fsm.service', '', d)}"

DEPENDS = " \
    libev \
    libmnl \
    jansson \
    libpcap \
    ccsp-common-library \
    dbus \
    rbus \
    protobuf-c-native \
    protobuf-c \
    curl \
    libmxml \
"

RDEPENDS:${PN} += " \
    libev \
    libmnl \
    jansson \
    ccsp-common-library \
    dbus \
    rbus \
    conntrack-tools \
    sysstat \
    util-linux \
    protobuf-c \
    libcurl \
    libmxml \
"

CFLAGS:append = " \
     -I${STAGING_INCDIR}/ccsp \
     -I${STAGING_INCDIR}/dbus-1.0 \
     -I${STAGING_LIBDIR}/dbus-1.0/include \
     -I${STAGING_INCDIR}/rtmessage \
"

EXTRA_OEMESON = "-Dtarget=rdkb -Dos_tr181_backend=ccsp"

do_install:append () {
    install -d ${D}${bindir}
    install -m 0755 ${B}/src/pfa/pfa ${D}${bindir}/pfa

    # Unless FSM runs on the host (PACKAGECONFIG fsm), it runs in the LCM
    # container. Remove FSM artifacts that meson install places in ${D} so
    # they don't trigger installed-vs-shipped QA.
    if ${@bb.utils.contains('PACKAGECONFIG', 'fsm', 'false', 'true', d)}; then
        rm -rf ${D}${datadir}/fsm
        rmdir --ignore-fail-on-non-empty ${D}${datadir} 2>/dev/null || true
    fi
    # The ODLs are only used with Ambiorix, which RDK-B does not have.
    rm -rf ${D}${sysconfdir}/amx
    rmdir --ignore-fail-on-non-empty ${D}${sysconfdir} 2>/dev/null || true
}

FILES:${PN} = "\
    ${bindir}/pfa \
    ${@bb.utils.contains('PACKAGECONFIG', 'fsm', '${bindir}/fsm ${datadir}/fsm', '', d)} \
"

FILES:${PN}-dbg = "\
    ${bindir}/.debug \
    ${prefix}/src/debug \
"
