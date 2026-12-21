FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = " \
    file://lighttpd_php.conf.broadband \
    file://lighttpd_jst.conf.broadband \
"

do_install:append() {
    install -d ${D}${sysconfdir}
}

do_install:append:broadband() {
    if [ "${@bb.utils.contains("DISTRO_FEATURES", "webui_jst", "yes", "no", d)}" = "yes" ]; then
        install -m 0644 ${WORKDIR}/lighttpd_jst.conf.broadband ${D}${sysconfdir}/lighttpd.conf
    else
        install -m 0644 ${WORKDIR}/lighttpd_php.conf.broadband ${D}${sysconfdir}/lighttpd.conf
    fi
}

RDEPENDS:${PN}:append = " \
    lighttpd-module-fastcgi \
    lighttpd-module-proxy \
    "
