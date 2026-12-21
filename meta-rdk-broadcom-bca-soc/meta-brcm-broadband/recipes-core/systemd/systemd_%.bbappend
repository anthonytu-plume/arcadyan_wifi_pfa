FILESEXTRAPATHS:prepend := "${THISDIR}:"

SRC_URI:append = " \
    file://10-base-permissions.rules \
    file://11-ubi-no-blkid.rules \
    file://50-storage.rules \
    file://60-network.rules \
    file://70-wireless.rules \
    file://udev_storage.sh \
    file://storage-mount@.service \
    file://make_root_symlink.sh \
    file://20-malloc.conf \
"

FILES_${PN} += " \
    ${sysconfdir}/udev/rules.d \
    ${sysconfdir}/udev_storage.sh \
    ${sysconfdir}/make_root_symlink.sh \
    ${systemd_system_unitdir}/storage-mount@.service \
    ${sysconfdir}/systemd/system.conf.d/20-malloc.conf \
"

SYSTEMD_SERVICE:${PN} += " \
    storage-mount@.service \
"

do_install:append() {
    # rm -r ${D}/usr/lib/tmpfiles.d/etc.conf
    rm -f ${D}/etc/systemd/system/getty.target.wants/getty@tty1.service

    # Udev rules
    install -m 644 ${WORKDIR}/10-base-permissions.rules ${D}/${sysconfdir}/udev/rules.d/
    install -m 644 ${WORKDIR}/11-ubi-no-blkid.rules ${D}/${sysconfdir}/udev/rules.d/

    # Mask 75-probe_mtd.rules to prevent mtd_probe from causing EBUSY on gluebi volumes
    ln -s /dev/null ${D}/${sysconfdir}/udev/rules.d/75-probe_mtd.rules

    install -m 644 ${WORKDIR}/50-storage.rules ${D}/${sysconfdir}/udev/rules.d/
    install -m 644 ${WORKDIR}/60-network.rules  ${D}/${sysconfdir}/udev/rules.d/
    install -m 644 ${WORKDIR}/70-wireless.rules ${D}/${sysconfdir}/udev/rules.d/
    install -m 755 ${WORKDIR}/udev_storage.sh ${D}/${sysconfdir}/
    install -m 755 ${WORKDIR}/make_root_symlink.sh ${D}/${sysconfdir}/

    # Install systemd service files for storage mounting
    install -d ${D}${systemd_system_unitdir}
    install -m 644 ${WORKDIR}/storage-mount@.service ${D}${systemd_system_unitdir}/

    # Watchdog configs
    sed -i 's/#RebootWatchdogSec=10min/RebootWatchdogSec=45sec/g' ${D}/${sysconfdir}/systemd/system.conf
    sed -i 's/#RuntimeWatchdogSec=off/RuntimeWatchdogSec=30sec/g' ${D}/${sysconfdir}/systemd/system.conf
    sed -i 's/#WatchdogDevice=/WatchdogDevice=\/dev\/watchdog/g' ${D}/${sysconfdir}/systemd/system.conf

    # Global memory optimization: install manager drop-in to clamp glibc malloc arenas and thresholds
    install -d ${D}${sysconfdir}/systemd/system.conf.d
    install -m 644 ${WORKDIR}/20-malloc.conf ${D}${sysconfdir}/systemd/system.conf.d/

    # journald configs to save memory
    sed -i 's/^[#[:space:]]*SystemMaxUse=.*/SystemMaxUse=2M/g' ${D}/${sysconfdir}/systemd/journald.conf
    sed -i 's/^[#[:space:]]*RuntimeMaxUse=.*/RuntimeMaxUse=2M/g' ${D}/${sysconfdir}/systemd/journald.conf
    sed -i 's/^[#[:space:]]*SystemMaxFileSize=.*/SystemMaxFileSize=512K/g' ${D}/${sysconfdir}/systemd/journald.conf
    sed -i 's/^[#[:space:]]*RuntimeMaxFileSize=.*/RuntimeMaxFileSize=512K/g' ${D}/${sysconfdir}/systemd/journald.conf
    sed -i 's/^[#[:space:]]*RateLimitIntervalSec=.*/RateLimitIntervalSec=30s/g' ${D}/${sysconfdir}/systemd/journald.conf
    sed -i 's/^[#[:space:]]*RateLimitBurst=.*/RateLimitBurst=100/g' ${D}/${sysconfdir}/systemd/journald.conf
    sed -i 's/^[#[:space:]]*ForwardToSyslog=.*/ForwardToSyslog=no/g' ${D}/${sysconfdir}/systemd/journald.conf
    sed -i 's/^[#[:space:]]*Compress=.*/Compress=yes/g' ${D}/${sysconfdir}/systemd/journald.conf
    sed -i 's/^[#[:space:]]*ReadKMsg=.*/ReadKMsg=no/g' ${D}/${sysconfdir}/systemd/journald.conf

    # 40s is too long for panic timeout, 5 seconds is enough.
    if [ -f ${D}${sysconfdir}/sysctl.d/50-panic.conf ]; then
        sed -i 's/kernel.panic = .*/kernel.panic = 5/g' ${D}${sysconfdir}/sysctl.d/50-panic.conf
    fi
}


RRECOMMENDS:remove = " udev-hwdb"
RRECOMMENDS:${PN}:remove:broadband = "util-linux-swaponoff util-linux-losetup"
