SUMMARY = "Writable directories required by prpl LCM (cthulhu/rlyeh/timingila)"
DESCRIPTION = "The rootfs is a read-only squashfs. LCM needs /etc/config (odl save \
data) and a writable storage root (images, blobs, bundles, container storage). \
This recipe provides /etc/config as tmpfs (or a link into /data) and creates the \
storage root ${LCM_ROOT_DIR} on /data. The LCM config files are pointed at it by \
classes/lcm-paths.bbclass (IMAGE_CLASSES += \"lcm-paths\"). NOTE: do not use a \
/lcm -> /data/lcm symlink, cthulhu refuses to extract layers through symlinks."
LICENSE = "CLOSED"

SRC_URI = "file://etc-config.mount"

S = "${WORKDIR}"

# --- /etc/config -----------------------------------------------------------
# "tmpfs": /etc/config is a tmpfs mount, content lost on reboot (default)
# "data" : /etc/config is a link to ${LCM_CONFIG_DATA_DIR}, content persistent
LCM_CONFIG_MODE ?= "tmpfs"
LCM_CONFIG_DATA_DIR ?= "/data/lcm/config"
LCM_CONFIG_TMPFS_SIZE ?= "4m"
LCM_CONFIG_SUBDIRS ?= "cthulhu rlyeh"

# --- /lcm ------------------------------------------------------------------
# storage root on the writable, persistent /data partition (must be a real path,
# no symlink in it: see lcm-paths.bbclass)
LCM_ROOT_DIR ?= "/data/lcm"
LCM_ROOT_SUBDIRS ?= "cthulhu rlyeh rlyeh/images rlyeh/blobs celephais celephais/bundles"

# Services that must start after the directories exist
LCM_SERVICES ?= "lcm-cthulhu lcm-rlyeh lcm-timingila"

do_install() {
    tmpf=${D}${sysconfdir}/tmpfiles.d/lcm-config.conf
    install -d ${D}${sysconfdir}/tmpfiles.d

    # ---- storage root on /data (created at boot, /data is not part of the image)
    echo "d ${LCM_ROOT_DIR} 0755 root root -" > ${tmpf}
    for s in ${LCM_ROOT_SUBDIRS}; do
        echo "d ${LCM_ROOT_DIR}/$s 0755 root root -" >> ${tmpf}
    done

    # ---- /etc/config
    if [ "${LCM_CONFIG_MODE}" = "data" ]; then
        ln -snf ${LCM_CONFIG_DATA_DIR} ${D}${sysconfdir}/config
        base=${LCM_CONFIG_DATA_DIR}
        echo "d ${base} 0755 root root -" >> ${tmpf}
    else
        install -d ${D}${sysconfdir}/config
        install -d ${D}${systemd_system_unitdir}
        install -m 0644 ${WORKDIR}/etc-config.mount ${D}${systemd_system_unitdir}/etc-config.mount
        sed -i -e 's|@SIZE@|${LCM_CONFIG_TMPFS_SIZE}|g' ${D}${systemd_system_unitdir}/etc-config.mount
        install -d ${D}${systemd_system_unitdir}/local-fs.target.wants
        ln -snf ../etc-config.mount ${D}${systemd_system_unitdir}/local-fs.target.wants/etc-config.mount
        base=/etc/config
        echo "d ${base} 0755 root root -" >> ${tmpf}
    fi
    for s in ${LCM_CONFIG_SUBDIRS}; do
        echo "d ${base}/$s 0755 root root -" >> ${tmpf}
    done

    # ---- order LCM services after the dirs exist
    for svc in ${LCM_SERVICES}; do
        install -d ${D}${systemd_system_unitdir}/$svc.service.d
        {
            echo "[Unit]"
            echo "RequiresMountsFor=/data"
            echo "After=systemd-tmpfiles-setup.service"
        } > ${D}${systemd_system_unitdir}/$svc.service.d/10-lcm-dirs.conf
    done
}

FILES:${PN} += " \
    ${sysconfdir}/config \
    ${sysconfdir}/tmpfiles.d/lcm-config.conf \
    ${systemd_system_unitdir} \
"
