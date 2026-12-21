FILESEXTRAPATHS:prepend := "${THISDIR}:"
SRC_URI:append = " \
        file://parodus.service \
        file://parodus_start.sh \
"


do_install:append() {
    install -d ${D}${systemd_unitdir}/system
    install -d ${D}${base_libdir_native}/rdk
    install -m 0644 ${S}/../parodus.service ${D}${systemd_unitdir}/system
    install -m 0755 ${S}/../parodus_start.sh ${D}${base_libdir_native}/rdk
}

SYSTEMD_SERVICE:${PN}:append = " parodus.service"

FILES:${PN}:append = " \
     ${systemd_unitdir}/system/parodus.service \
     ${base_libdir_native}/rdk/parodus_start.sh \
"
