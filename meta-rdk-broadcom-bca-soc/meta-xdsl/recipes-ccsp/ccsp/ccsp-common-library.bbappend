FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = " \
    file://XdslJsonHalServer.service \
"

do_install:append:class-target () {
    install -d ${D}${systemd_unitdir}/system
    install -D -m 0644 ${WORKDIR}/XdslJsonHalServer.service ${D}${systemd_unitdir}/system/XdslJsonHalServer.service
    install -D -m 0644 ${S}/systemd_units/RdkXdslManager.service ${D}${systemd_unitdir}/system/RdkXdslManager.service
    sed -i "/Description=Description=RdkXdslManager service/a After=XdslJsonHalServer.service" ${D}${systemd_unitdir}/system/RdkXdslManager.service
}


SYSTEMD_SERVICE:${PN} += "XdslJsonHalServer.service"
SYSTEMD_SERVICE:${PN} += "RdkXdslManager.service"


FILES:${PN}:append = " \
    ${systemd_unitdir}/system/XdslJsonHalServer.service \
    ${systemd_unitdir}/system/RdkXdslManager.service \
"

