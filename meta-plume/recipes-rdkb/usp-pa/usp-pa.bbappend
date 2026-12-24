FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI += "file://0001-fix-heap-corruption-in-CheckRbusProviderRunning.patch;patchdir=../.."
SRC_URI += "file://0002-fix-bugs-in-LCM_setupRbusTable.patch;patchdir=../.."
SRC_URI += "file://0003-CORE-1662-expose-scalar-InstallDU-args-via-USP-PA.patch;patchdir=../.."
SRC_URI += "file://0004-CORE-1662-marshal-composite-InstallDU-args.patch;patchdir=../.."
SRC_URI += "file://0005-CORE-2077-add-em-rbus-method-command.patch;patchdir=../.."
SRC_URI += "file://0006-register-singleton-extra-objects.patch;patchdir=../.."
SRC_URI += "file://0007-trim-method-sync-token.patch;patchdir=../.."
SRC_URI += "file://0008-flush-dns-relay-cache.patch;patchdir=../.."
SRC_URI += "file://0009-expose-all-lcm-operation-args.patch;patchdir=../.."
SRC_URI += "file://0010-usp-pa-complete-lcm-operations.patch;patchdir=../.."
SRC_URI += "file://0011-fix-lcm-event-dispatch.patch;patchdir=../.."
SRC_URI += "file://0012-accept-json-values-for-composite-args.patch;patchdir=../.."
SRC_URI += "file://0013-CORE-2773-Refresh-SoftwareModules-instances-from-rbu.patch;patchdir=../.."

SRC_URI += "file://conf/plume_extra_dm_objs.conf"
SRC_URI += "file://conf/plume_extra_dm_params.conf"

# LCM containers bind-mount /run/usp (the broker sockets) from the host, and
# LXC refuses to start a container whose mount source is missing. obuspa only
# creates the directory once usp-pa.service is past its wait for the WAN,
# which is well after Cthulhu starts containers at boot. tmpfiles creates it
# early instead, and obuspa reuses it (CORE-2778).
SRC_URI += "file://usp-pa-tmpfiles.conf"

do_install:append() {
    cat ${WORKDIR}/conf/plume_extra_dm_objs.conf  >> ${D}${sysconfdir}/usp-pa/usp_dm_objs.conf
    cat ${WORKDIR}/conf/plume_extra_dm_params.conf >> ${D}${sysconfdir}/usp-pa/usp_dm_params.conf

    install -d ${D}${nonarch_libdir}/tmpfiles.d
    install -m 0644 ${WORKDIR}/usp-pa-tmpfiles.conf ${D}${nonarch_libdir}/tmpfiles.d/usp-pa.conf
}

FILES:${PN} += "${nonarch_libdir}/tmpfiles.d/usp-pa.conf"

TARGET_CFLAGS += " ${@bb.utils.contains('DISTRO_FEATURES', 'lcm-images', ' -DINCLUDE_LCM_DATAMODEL ', '', d)}"
