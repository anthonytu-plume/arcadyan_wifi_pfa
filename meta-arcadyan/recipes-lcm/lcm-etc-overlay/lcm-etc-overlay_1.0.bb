SUMMARY = "Writable /etc through an overlay (needed by useradd in cthulhu)"
DESCRIPTION = "The rootfs is a read-only squashfs. cthulhu runs 'useradd -r cthulhu_N' \
for every container, which needs to lock and rewrite /etc/passwd, /etc/group and \
/etc/shadow. etc-overlay.service mounts an overlay on /etc (upper layer on the \
writable /data partition) once /data is mounted, and keeps the mounts that already \
exist below /etc. Only the LCM services wait for it. Needs CONFIG_OVERLAY_FS."
LICENSE = "CLOSED"

SRC_URI = " \
    file://etc-overlay.sh \
    file://etc-overlay.service \
"
S = "${WORKDIR}"

# Directory (on a writable, persistent partition) holding upper/ and work/
LCM_ETC_OVERLAY_BASE ?= "/data/ovl/etc"
# Services that need the writable /etc
LCM_ETC_OVERLAY_SERVICES ?= "lcm-cthulhu lcm-rlyeh lcm-timingila"

do_install() {
    install -d ${D}${libexecdir}
    install -m 0755 ${WORKDIR}/etc-overlay.sh ${D}${libexecdir}/etc-overlay.sh

    install -d ${D}${systemd_system_unitdir}
    install -m 0644 ${WORKDIR}/etc-overlay.service ${D}${systemd_system_unitdir}/etc-overlay.service
    sed -i -e 's|@UPPER_BASE@|${LCM_ETC_OVERLAY_BASE}|g' \
           -e 's|@LIBEXEC@|${libexecdir}|g' \
           ${D}${systemd_system_unitdir}/etc-overlay.service

    install -d ${D}${systemd_system_unitdir}/multi-user.target.wants
    ln -snf ../etc-overlay.service ${D}${systemd_system_unitdir}/multi-user.target.wants/etc-overlay.service

    for svc in ${LCM_ETC_OVERLAY_SERVICES}; do
        install -d ${D}${systemd_system_unitdir}/$svc.service.d
        printf '[Unit]\nRequires=etc-overlay.service\nAfter=etc-overlay.service\n' \
            > ${D}${systemd_system_unitdir}/$svc.service.d/20-etc-overlay.conf
    done
}

FILES:${PN} += "${libexecdir}/etc-overlay.sh ${systemd_system_unitdir}"
