# Enable obuspa protocol trace (-p) without touching meta-rdk-broadband
FILESEXTRAPATHS:prepend := "${THISDIR}:"

SRC_URI += "file://conf/ca.pem"
SRC_URI += "file://conf/client.pem"
SRC_URI += "file://conf/client_dec.key"
SRC_URI += "file://conf/ISRG_Root_X1.crt"
SRC_URI += "file://conf/ISRG_Root_X2.crt"
do_install:append() {
    install -m 0644 ${WORKDIR}/conf/ca.pem ${D}${sysconfdir}/usp-pa
    install -m 0644 ${WORKDIR}/conf/client.pem ${D}${sysconfdir}/usp-pa
    install -m 0644 ${WORKDIR}/conf/client_dec.key ${D}${sysconfdir}/usp-pa
    install -m 0644 ${WORKDIR}/conf/ISRG_Root_X1.crt ${D}${sysconfdir}/usp-pa
    install -m 0644 ${WORKDIR}/conf/ISRG_Root_X2.crt ${D}${sysconfdir}/usp-pa
    sed -i '/^ExecStart=/ s/$/ -p/' ${D}${systemd_system_unitdir}/usp-pa.service
}
FILES:${PN} += "${sysconfdir}/usp-pa/ca.pem"
