EPON_MGR = "rdkeponmanager"

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = " \
    file://${EPON_MGR}.path \
"

do_install:append(){
    install -d ${D}${systemd_unitdir}/system
    install -D -m 0644 ${WORKDIR}/${EPON_MGR}.path ${D}${systemd_unitdir}/system/${EPON_MGR}.path
}

SYSTEMD_SERVICE:${PN} += "${EPON_MGR}.path"

FILES:${PN}:append = " \
    ${systemd_unitdir}/system/${EPON_MGR}.path \
"
