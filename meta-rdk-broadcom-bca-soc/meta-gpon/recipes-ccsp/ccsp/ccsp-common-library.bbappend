FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = " \
    file://RdkGponManager.path \
    file://0001-RdkGponManager.service-add-additional-dependencies.patch \
    file://gpon_json_hal_server.sh \
"

do_install:append:class-target () {
    install -d ${D}${systemd_unitdir}/system
    install -D -m 0644 ${WORKDIR}/RdkGponManager.path ${D}${systemd_unitdir}/system/RdkGponManager.path
    install -D -m 0644 ${S}/systemd_units/RdkGponManager.service ${D}${systemd_unitdir}/system/RdkGponManager.service
    install -m 777 ${WORKDIR}/gpon_json_hal_server.sh ${D}/usr/ccsp/gpon_json_hal_server.sh
}


SYSTEMD_SERVICE:${PN} += " RdkGponManager.path"

FILES:${PN}:append = " \
    ${systemd_unitdir}/system/RdkGponManager.path \
    ${systemd_unitdir}/system/RdkGponManager.service \
    /usr/ccsp/gpon_json_hal_server.sh \
"

