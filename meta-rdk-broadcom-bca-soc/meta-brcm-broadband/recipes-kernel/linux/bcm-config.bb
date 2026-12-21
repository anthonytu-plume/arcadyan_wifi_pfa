DESCRIPTION = "BCA userspace"
LICENSE = "CLOSED"

inherit brcm_utilities

DEPENDS += "gcc-runtime openssl-native bison-native zlib util-linux-libuuid "
DEPENDS += "pkgconfig-native util-linux-libuuid-native" 
PKG_CONFIG_PATH_ADD="${PKG_CONFIG_PATH}:/usr/lib/x86_64-linux-gnu/pkgconfig"
#for user space
DEPENDS += "json-c jansson libnl libxcrypt openssl curl"

#BUILD_BCM_BSTORM has required cmake version bigger than 3.26.5
DEPENDS += " ${@bb.utils.contains('BUILD_BCM_BSTORM', 'y', 'cmake-native', '', d)}"

FILESEXTRAPATHS:prepend := "${RDK_ROOT_PATH}/${BCASDK_DIR}:"
S = "${WORKDIR}/source"
SRC_URI += "file://data-model/;subdir=source"
SRC_URI += "file://make.deprules;subdir=source"
SRC_URI += "file://create_web.mk;subdir=source"
SRC_URI += "file://packages/dsl/base/;subdir=source"
SRC_URI += "file://packages/dsl/mgmt/;subdir=source"
SRC_URI += "file://make.voice;subdir=source"
SRC_URI += "file://kernel/linux-6.18/;subdir=source"
SRC_URI += "file://kernel/bcmkernel/;subdir=source"
#SRC_URI += "file://kernel/BcmKernelFeatures_LINUX_6_18_0.txt;subdir=source"
# Consumer SDK: release/maketargets is not included in the sanitized tarball
SRC_URI += "${@'file://release/maketargets;subdir=source' if not d.getVar('BCASDK_CONSUMER') else ''}"
SRC_URI += "file://rdp/;subdir=source"
SRC_URI += "file://shared/;subdir=source"
SRC_URI += "file://build/;subdir=source"
SRC_URI += "file://targets/;subdir=source"
SRC_URI += "file://hostTools/;subdir=source"
SRC_URI += "file://Makefile;subdir=source"
SRC_URI += "file://make.common;subdir=source"
SRC_URI += "file://make.toolchain;subdir=source"
SRC_URI += "file://make.wlan;subdir=source"
SRC_URI += "file://version.make;subdir=source"
#SRC_URI += "file://bootloaders/;subdir=source"
#this is needed for hostTools
#SRC_URI += "file://102-CBC.patch"
#note that PKG_CONFIG_DIR and PKG_CONFIG_PATH are set to recipe-sysroot/usr/lib/pkgconfig by bitbake

#SRC_URI += "file://101-rdp-links-userspace.patch"

#some shell script files are specifying /bin/bash, and the QA step in install is testing that bash is available
#https://stackoverflow.com/questions/64992832/disable-do-package-qa-during-bitbake
INSANE_SKIP:${PN} += "file-rdeps"


python () {
    # add /bcmdrivers src without wifi
    brcm_utilities.append_SRC_URI(d,
        "/bcmdrivers", [
        "/bcmdrivers/broadcom/net/wl"
        ])
}

do_configure[postfuncs] = ""

do_configure:prepend:aarch64 () {

    [[ -L  ${WORKDIR}/recipe-sysroot/bin ]] || \
       ln -s ${WORKDIR}/recipe-sysroot-native/usr/bin/aarch64-rdk-linux  ${WORKDIR}/recipe-sysroot/bin
}

do_configure:prepend:armv7a () {
    [[ -L  ${WORKDIR}/recipe-sysroot/bin ]] || \
       ln -s ${WORKDIR}/recipe-sysroot-native/usr/bin/arm-rdk-linux-gnueabi  ${WORKDIR}/recipe-sysroot/bin
}
do_configure () {
    echo ${WORKDIR}

    chmod u+w targets/arch/RDK.arch
    sed -i "s|^\+BRCM_ALT_ARM_TOOLCHAIN_TOPDIR=.*$|\+BRCM_ALT_ARM_TOOLCHAIN_TOPDIR=recipe-sysroot|" \
        targets/arch/RDK.arch
    sed -i "s|^\+BRCM_ALT_AARCH64_TOOLCHAIN_TOPDIR=.*$|\+BRCM_ALT_AARCH64_TOOLCHAIN_TOPDIR=recipe-sysroot|" \
        targets/arch/RDK.arch

    # Consumer SDK: targets/config.in is not present in the sanitized tarball
    ${@'' if d.getVar('BCASDK_CONSUMER') else 'sed -i "s|^.*BRCM_ALT_TOOLCHAIN_BASE||" targets/config.in'}

    env -i \
    GCC6="${GCC6_COMPILER}" \
    BRCM_ALT_TOOLCHAIN_BASE=${WORKDIR} \
    PATH=$PATH \
    RDKB_BCALINUX_SYSROOT=${WORKDIR}/recipe-sysroot \
    make -C ${S} \
    BRCM_MAX_JOBS=${BRCM_MAX_JOBS}  V=1 \
    PKG_CONFIG_PATH=${PKG_CONFIG_PATH_ADD} PROFILE=${BRCM_SOC_PROFILE} \
    sanity_check \
    pbuildvar \
    headers_install
}

do_compile () {
}

FILES:${PN} += "/bcm-config/* /bcm-config/.last_profile "
do_install () {
    echo XXXXX
    pwd
    env
    echo XXXXX
    mkdir -p  ${D}/bcm-config/build
    cp ${B}/build/.done_bcmdrivers_autogen   ${D}/bcm-config/build
    cp ${B}/build/.done_kernellinks          ${D}/bcm-config/build
    cp ${B}/build/.done_pre_kernelbuild      ${D}/bcm-config/build

    mkdir -p ${D}/bcm-config/targets/
    cp -a --no-preserve=ownership ${B}/targets/${BRCM_SOC_PROFILE} ${D}/bcm-config/targets/
    cp -a --no-preserve=ownership ${B}/.last_profile ${D}/bcm-config/

    #required for kernel build
    mkdir -p ${D}/bcm-config/kernel/linux-6.18/
    cp ${B}/kernel/linux-6.18/.config ${D}/bcm-config/kernel/linux-6.18/
    mkdir -p ${D}/bcm-config/bcmdrivers
    cp bcmdrivers/Kconfig.autogen ${D}/bcm-config/bcmdrivers
    cp bcmdrivers/Makefile.autogen ${D}/bcm-config/bcmdrivers
    #end required for kernel build
}

SYSROOT_DIRS += "/bcm-config "
