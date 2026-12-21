require basd.inc

python __anonymous() {
    if d.getVar('BCASDK_CONSUMER'):
        raise bb.parse.SkipRecipe("basd2 pre-built binaries are not available in the consumer SDK")
}

# SRC_URI configuration
FILESEXTRAPATHS:prepend := "${RDK_ROOT_PATH}/${BCASDK_DIR}/userspace/private/apps/:"
SRC_URI += "file://basd2"
SRC_URI += "file://broadcom-basrdd.service"
SRC_URI += "file://broadcom_basrdd.sh"
BAS_BINARY_DIR = "${WORKDIR}/basd2"
BAS_BINARY_NAME_SUFFIX = "_${PROFILE_ARCH}.shipped"

# Task configuration
do_configure[noexec] = "1"
do_compile[noexec] = "1"

INSANE_SKIP:${PN} += "file-rdeps"

do_install() {
    mkdir -p ${D}/${base_libdir}
    mkdir -p ${D}/${base_bindir}
    mkdir -p ${D}/etc
    mkdir -p ${D}/${base_libdir}/systemd/system/
    mkdir -p ${D}/usr/include/
    install -p -m 755 -t ${D}/etc ${WORKDIR}/broadcom_basrdd.sh
    cp -a --no-preserve=ownership ${WORKDIR}/broadcom-basrdd.service ${D}/${base_libdir}/systemd/system/
    ln -sf /data/bas ${D}/etc/bas

    cp ${BAS_BINARY_DIR}/include_saved/* ${D}/usr/include/
    cp -a --no-preserve=ownership ${BAS_BINARY_DIR}/rdd${BAS_BINARY_NAME_SUFFIX} \
        ${D}/${base_bindir}/rdd
    cp -a --no-preserve=ownership ${BAS_BINARY_DIR}/rgclient${BAS_BINARY_NAME_SUFFIX} \
        ${D}/${base_bindir}/rgclient
    cp -a --no-preserve=ownership ${BAS_BINARY_DIR}/librdd-client.so${BAS_BINARY_NAME_SUFFIX} \
        ${D}/${base_libdir}/librdd-client.so
    cp -a --no-preserve=ownership ${BAS_BINARY_DIR}/libsentinel.so${BAS_BINARY_NAME_SUFFIX} \
        ${D}/${base_libdir}/libsentinel.so
    if [[ "${BRCM_WIFI_SUPPORT}" = "y" ]]; then
        cp -a --no-preserve=ownership ${BAS_BINARY_DIR}/rdd_wifi${BAS_BINARY_NAME_SUFFIX} \
            ${D}/${base_bindir}/rdd_wifi
        cp -a --no-preserve=ownership ${BAS_BINARY_DIR}/wifi_hal_test${BAS_BINARY_NAME_SUFFIX} \
            ${D}/${base_bindir}/wifi_hal_test
    fi
}
