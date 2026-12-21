FILESEXTRAPATHS:prepend = "${@'%s/userspace/private/apps/wlan/rdk:' % d.getVar('BCASDK_ROOT') if d.getVar('BCASDK_CONSUMER') else '%s/main/components/rdk/ccsp/hal:' % d.getVar('WLIMPL_PATH')}"
BRCM_WIFI_DRIVER_VER ??= "1.0"

BB_STRICT_CHECKSUM = "0"
WIFI_SRC_ENTRIES = "file://wifi;name=wlanhal \
    file://0001-rdkb_hal_wifi_broadcom_configure.patch;patchdir=../.. \
    file://0002-One_wifi_hal.patch;patchdir=../.. \
    file://0003-SWRDKB-2520_no_op_class.patch;patchdir=../.. \
    "
SRC_URI:append = " ${WIFI_SRC_ENTRIES}"
#these files are not needed in the consumer build, we use prebuilt binaries
SRC_URI:remove = "${@ d.getVar('WIFI_SRC_ENTRIES') if d.getVar('BCASDK_CONSUMER') else '' }"

PV = "${BRCM_WIFI_DRIVER_VER}"

IS_CONSUMER_BUILD := "${@bb.utils.contains('BCASDK_CONSUMER', '1', 'y', 'n', d)}"

do_configure:prepend() {
    if [ "${IS_CONSUMER_BUILD}" = "y" ]; then
        bbnote "Consumer SDK: skipping WiFi HAL configure, using .shipped binary"
        exit 0
    fi
    ln -sf ${S}/../../README ${S}/README
    ln -sf ${S}/../../COPYING ${S}/COPYING
    ln -sf ${S}/../../LICENSE ${S}/LICENSE
    touch ${S}/NEWS
    touch ${S}/AUTHORS
    touch ${S}/ChangeLog
    #Due to bcalinux compiling,some .o file maybe existing already, remove it for clean build
    rm -rf ${S}/*.o
    # temporary workaround to deal with wifi_hal.h header file difference TODO
    # cp -f ${BCALINUX_ROOT}/userspace/private/apps/wlan/cmwifi/wifi_hal.h  ${TMPDIR}/sysroots/${MACHINE}/usr/include/ccsp/wifi_hal.h
}

do_pre_fetch() {
	pushd ${BCASDK_ROOT}
	if [[ -f ./patches/utility.sh ]]; then
		./patches/utility.sh ${BCASDK_ROOT} ${WLIMPL_PATH}
	fi
	popd
}

addtask pre_fetch before do_fetch
FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

