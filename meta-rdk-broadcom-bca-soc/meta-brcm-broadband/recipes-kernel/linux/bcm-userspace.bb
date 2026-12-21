DESCRIPTION = "BCA userspace"
LICENSE = "CLOSED"

inherit brcm_utilities

DEPENDS += "gcc-runtime openssl-native bison-native zlib util-linux-libuuid cjson"
DEPENDS += "pkgconfig-native util-linux-libuuid-native"
PKG_CONFIG_PATH_ADD="${PKG_CONFIG_PATH}:/usr/lib/x86_64-linux-gnu/pkgconfig"
#for user space
DEPENDS += "json-c jansson libnl libxcrypt openssl curl lzo dtc libpcre2 libcbor "
RDEPENDS:${PN} += "json-c jansson libnl libxcrypt openssl curl lzo dtc libpcre2 libcbor "
#DEPENDS += "linux-libc-headers "

#BUILD_BCM_BSTORM has required cmake version bigger than 3.26.5
DEPENDS += " ${@bb.utils.contains('BUILD_BCM_BSTORM', 'y', 'cmake-native', '', d)}"

#broadcom-mountdata.service depends on mke2fs
RDEPENDS:${PN} += "e2fsprogs-mke2fs"

#broadcom-env-setup.service and Fwupgrade depend on mtd-utils
RDEPENDS:${PN} += " ${@bb.utils.contains('BUILD_MTDUTILS', 'y', 'mtd-utils mtd-utils-ubifs', '', d)}"

FILESEXTRAPATHS:prepend := "${RDK_ROOT_PATH}/${BCASDK_DIR}:"
S = "${WORKDIR}/source"
SRC_URI += "file://data-model/;subdir=source"
SRC_URI += "file://make.deprules;subdir=source"
SRC_URI += "file://create_web.mk;subdir=source"
SRC_URI += "file://packages/dsl/base/;subdir=source"
SRC_URI += "file://packages/dsl/mgmt/;subdir=source"
SRC_URI += "file://packages/common/base/;subdir=source"
SRC_URI += "file://packages/common/mgmt/;subdir=source"
SRC_URI += "file://make.voice;subdir=source"
SRC_URI += "file://kernel/bcmkernel/;subdir=source"
#SRC_URI += "file://kernel/BcmKernelFeatures_LINUX_5_15_0.txt;subdir=source"

#for bstorm
SRC_URI += " ${@bb.utils.contains('BUILD_BCM_BSTORM', 'y', 'file://packages/ai/;subdir=source', '', d)}"

#for dpi
SRC_URI += "${@bb.utils.contains('BUILD_DPI', 'y', \
            'file://userspace/private/apps/dpictl;subdir=source \
             file://userspace/private/apps/dpid;subdir=source \
             file://0002-dpi-build-issue.patch; \
             file://userspace/private/apps/dpieng;subdir=source \
             file://userspace/private/libs/dpictl;subdir=source', '', d)}"

#for optee
SRC_URI += "${@bb.utils.contains('BCM_OPTEE', 'y', \
            'file://userspace/public/libs/libteec;subdir=source \
             file://userspace/private/apps/teec_hello;subdir=source \
             file://userspace/private/apps/teec_pkcs;subdir=source \
             file://userspace/private/apps/teec_sec_key;subdir=source \
             file://userspace/private/apps/teec_sotp;subdir=source \
             file://userspace/public/apps/tee_supplicant;subdir=source', '', d)}"

#bpmctl_common.h
SRC_URI += "file://bcmdrivers/broadcom/include/bcm963xx/;subdir=source"

#bcm_mcast.h
SRC_URI += "file://bcmdrivers/opensource/include/bcm963xx/;subdir=source"

#phy_macsec_common.h
SRC_URI += "file://bcmdrivers/opensource/phy/;subdir=source"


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

VOICE_SRC_URI="file://userspace/private/libs/xchg;subdir=source \
               file://userspace/private/libs/bcm_voice_hal;subdir=source \
               file://userspace/private/apps/voice;subdir=source"
SRC_URI += " ${@bb.utils.contains('BRCM_VOICE_ENABLE', 'y', d.getVar('VOICE_SRC_URI'), '', d)}"

#note that PKG_CONFIG_DIR and PKG_CONFIG_PATH are set to recipe-sysroot/usr/lib/pkgconfig by bitbake

SRC_URI += "file://101-userspace-targets.patch"
#SRC_URI += "file://200-rdp-flags-includes.patch"
SRC_URI += "${@bb.utils.contains('BRCM_PKTCBL_ENABLE', 'y', 'file://0001-dpoe-pktcbl-build-issue.patch', ''  , d)}"

#This is a config file used to generate SRC_URI userspace appends.
#It is needed to be added to SRC_URI because the change of it should trigger bcm-userspace rebuilt.
SRC_URI += "file://bcm-userspace-srcuri.cfg"

FILES:${PN} = "${base_libdir}/* ${base_bindir}/* /etc/* /opt/* ${libdir}/* ${sbindir}/* ${bindir}/* /usr/local/etc/* /webs"
FILES:${PN}-dev = "${includedir}/ /bcm_userspace "
SYSROOT_DIRS += "/bcm_userspace "

python () {
    cfgfile = os.path.join(d.getVar("THISDIR"), "bcm-userspace/bcm-userspace-srcuri.cfg")
    # Use generate_SRC_URI_validate to skip missing sources instead of failing
    brcm_utilities.generate_SRC_URI_validate(cfgfile, "file://", ";subdir=source", validate_paths=True)
}

# for proper handle of the services from bcm-userspace
inherit systemd
SYSTEMD_SERVICE:${PN} = "           \
    broadcom-mountdata.service      \
    broadcom-drivers.service        \
    broadcom-static-nodes.service   \
    broadcom-env-setup.service      \
    broadcom-savebootlog.service    \
"
SYSTEMD_SERVICE:${PN} += "${@bb.utils.contains('BUILD_DPI', 'y', 'broadcom-dpi.service', '', d)}"
SYSTEMD_SERVICE:${PN} += "${@bb.utils.contains('BUILD_SERDES_VI', 'y','broadcom-serdes_vi.service', '', d)}"
SYSTEMD_SERVICE:${PN} += "${@'broadcom-linkd.service' if os.path.isfile(d.expand('${D}${base_libdir}/systemd/system/broadcom-linkd.service')) else ''}"

SYSTEMD_AUTO_ENABLE:${PN} = "enable"

require bcauserspace.inc

do_configure[postfuncs] = ""

do_configure:prepend:aarch64 () {

    [[ -L  ${WORKDIR}/recipe-sysroot/bin ]] || \
       ln -s ${WORKDIR}/recipe-sysroot-native/usr/bin/aarch64-rdk-linux  ${WORKDIR}/recipe-sysroot/bin
}

do_configure:prepend:armv7a () {
    [[ -L  ${WORKDIR}/recipe-sysroot/bin ]] || \
       ln -s ${WORKDIR}/recipe-sysroot-native/usr/bin/arm-rdk-linux-gnueabi  ${WORKDIR}/recipe-sysroot/bin
}

DEPENDS += "bcm-config"
do_package_qa[noexec] = "1"
# QA Issue: File '/bin/voice' from bcm-userspace was already stripped, this will prevent future debugging! [already-stripped]
INSANE_SKIP:${PN} += "already-stripped"
INSANE_SKIP:${PN} += "ldflags"

do_configure () {
    echo ${WORKDIR}

    chmod u+w targets/arch/RDK.arch
    sed -i "s|^\+BRCM_ALT_ARM_TOOLCHAIN_TOPDIR=.*$|\+BRCM_ALT_ARM_TOOLCHAIN_TOPDIR=recipe-sysroot|" \
        targets/arch/RDK.arch
    sed -i "s|^\+BRCM_ALT_AARCH64_TOOLCHAIN_TOPDIR=.*$|\+BRCM_ALT_AARCH64_TOOLCHAIN_TOPDIR=recipe-sysroot|" \
        targets/arch/RDK.arch

    # targets/config.in is not present in consumer SDK
    ${@'' if d.getVar('BCASDK_CONSUMER') else 'sed -i "s|^.*BRCM_ALT_TOOLCHAIN_BASE||" targets/config.in'}

    #openssl include files used by voice, get them from the RDK openssl package.
    #don't use anything else from RDK sysroot, because voice will use a specific
    #gcc-5.3 toolchain that can't be contaminated with the RDK toolchain includes
    # Consumer SDK has no voice source tree (userspace/private/apps/voice/inc/ absent)
    if [ "${BRCM_VOICE_ENABLE}" = "y" ] && [ "${BCASDK_CONSUMER}" != "1" ]; then
        [[ -L ${S}/userspace/private/apps/voice/inc/openssl ]] || \
            ln -s ${WORKDIR}/recipe-sysroot/usr/include/openssl \
            ${S}/userspace/private/apps/voice/inc/openssl
    fi
    #end voice openssl

    # modern libnl install their include files in
    # include/libnl<version>/netlink
    # normally, the package will be compiled with CFLAGS=-I${includedir}/libnl3
    # but since we can't add CFLAGS to top SDK Makefile, solving this by a soft link.
    [[ -L ${WORKDIR}/recipe-sysroot/usr/include/netlink ]] || \
      ln -s ${WORKDIR}/recipe-sysroot/usr/include/libnl3/netlink \
      ${WORKDIR}/recipe-sysroot/usr/include/netlink

    # normally the package will be compiled with CFLAGS=-I${includedir}/libxml2.
    # but since we can't add CFLAGS to top SDK Makefile, solving this by a soft link.
    [[ -L ${WORKDIR}/recipe-sysroot/usr/include/libxml ]] || \
      ln -s ${WORKDIR}/recipe-sysroot/usr/include/libxml2/libxml \
      ${WORKDIR}/recipe-sysroot/usr/include/libxml

    rsync -a ${RECIPE_SYSROOT}/bcm-config/ ${S}

    # data-model/generate_from_dm.pl will access the dir to place vendor.am
    mkdir -p userspace/public/apps/obuspa/obuspa/src/vendor/
}

RDK_BUILD_FLAGS = "-Os"
RDK_BUILD_FLAGS:append = "${@bb.utils.contains('DISTRO_FEATURES', 'BAS', ' -DSUPPORT_BAS2', '', d)}"
RDK_LD_FLAGS = "${BRCM_PAGE_SIZE_LDFLAGS}"
do_compile () {
    echo PATH = $PATH
    echo PKG_CONFIG_PATH_ADD = ${PKG_CONFIG_PATH_ADD}
    echo PKG_CONFIG_PATH = $PKG_CONFIG_PATH
    echo RDK_BUILD_FLAGS = "${RDK_BUILD_FLAGS}"
    echo RDK_LD_FLAGS = "${RDK_LD_FLAGS}"

    #rdp soft links need to be there before user space build
    env -i \
    GCC6="${GCC6_COMPILER}" \
    BRCM_ALT_TOOLCHAIN_BASE=${WORKDIR} \
    PATH=$PATH \
    RDKB_BCALINUX_SYSROOT=${WORKDIR}/recipe-sysroot \
    make -C ${S} \
    BRCM_MAX_JOBS=${BRCM_MAX_JOBS}  V=1  \
    PKG_CONFIG_PATH=${PKG_CONFIG_PATH_ADD} PROFILE=${BRCM_SOC_PROFILE} \
    PREBUILD_DONE=y \
    rdp_link

    # note: hosttool_common is called by userspace target, do PREBUILD_DONE
    env -i \
    GCC6="${GCC6_COMPILER}" \
    BRCM_ALT_TOOLCHAIN_BASE=${WORKDIR} \
    PATH=$PATH \
    RDKB_BCALINUX_SYSROOT=${WORKDIR}/recipe-sysroot \
    make -C ${S} \
    BRCM_MAX_JOBS=${BRCM_MAX_JOBS}  V=1 \
    PKG_CONFIG_PATH=${PKG_CONFIG_PATH_ADD} PROFILE=${BRCM_SOC_PROFILE} \
    PREBUILD_DONE=y RDK_BUILD_FLAGS="${RDK_BUILD_FLAGS}" RDK_LD_FLAGS="${RDK_LD_FLAGS}" \
    userspace rtpolicy_gen_metadata
}

do_install () {
    mkdir -p ${D}/${includedir}
    if [ "${BCASDK_CONSUMER}" = "1" ]; then
        # Consumer SDK: fs.build/private/include is not populated; headers are pre-staged in source tree instead
        if [ -d "${S}/userspace/private/include" ]; then
            # consider using -L (dereference) here so that if Broadcom introduces 
            # symlinked headers into the SDK, the actual files are copied into the 
            # Yocto sysroot rather than broken links pointing to the build dir.
            cp -rLf ${S}/userspace/private/include/* ${D}/${includedir}
        fi
        if [ -e "${S}/packages/common/mgmt/bcm_generic_hal/bcm_generic_hal.h" ]; then
            cp ${S}/packages/common/mgmt/bcm_generic_hal/bcm_generic_hal.h ${D}/${includedir}
        elif [ -e "${S}/packages/common/mgmt/bcm_generic_hal/include/bcm_generic_hal.h" ]; then
            # Consumer SDK layout: header is under include/ subdir
            cp ${S}/packages/common/mgmt/bcm_generic_hal/include/bcm_generic_hal.h ${D}/${includedir}
        fi
    else
        cp -rLf ${S}/targets/${BRCM_SOC_PROFILE}/fs.build/private/include/* ${D}/${includedir}
    fi
    cp -rLf ${S}/targets/${BRCM_SOC_PROFILE}/fs.build/public/include/* ${D}/${includedir}
    rm -rf ${D}/usr/include/uuid
    cp -rLf ${S}/targets/${BRCM_SOC_PROFILE}/fs.build/bcmdrivers/include/* ${D}/${includedir}
    rm -rf ${D}/usr/include/expat*
    rm -rf ${D}/usr/include/libmnl
    rm -rf ${D}/usr/include/event*
    # provided by dtc
    rm -rf ${D}/usr/include/fdt.h
    rm -rf ${D}/usr/include/libfdt*.h

    cp -L ${S}/bcmdrivers/opensource/phy/*.h ${D}/${includedir}

    install_userspace_files

    # install image_linux files
    mkdir -p ${D}/bcm_userspace
    # Move etc/init.d to bcm_userspace/ to bypass Yocto sysvinit script deletion
    mv ${D}/etc/init.d ${D}/bcm_userspace/
}

do_install:append:brcm-rdpa () {
    # install rdp headers
    cd ${S}/rdp/projects/${RDP_PROJECT}/target && find -name "*.h" -exec cp -L -t "${D}/${includedir}" {} +  2>/dev/null || true
    # linenoise.h has been provided by linenoise
    rm -rf ${D}/${includedir}/linenoise.h
    mkdir -p ${D}/${includedir}/rdpflags
    cp -L ${S}/rdp/projects/${RDP_PROJECT}/make.proj_flags ${D}/${includedir}/rdpflags
    cp -L ${S}/rdp/drivers/rdpa_gpl/include/rdpa_ip_class.h ${D}/${includedir} 2>/dev/null || true
    cp -L ${S}/rdp/drivers/rdpa_gpl/include/rdpa_bridge.h ${D}/${includedir} 2>/dev/null || true
    cp -L ${S}/rdp/drivers/rdpa_gpl/include/rdpa_vlan.h ${D}/${includedir} 2>/dev/null || true
}


do_install:append() {
    if [ -n "${@bb.utils.contains('DISTRO_FEATURES', 'BAS', 'true', '', d)}" -a "${BRCM_WIFI_SUPPORT}" = "y" ]; then
        install -d ${D}/${includedir}
        install -m 0644 ${S}/bcmdrivers/broadcom/net/wl/${WLIMPL_DIR}/main/src/include/typedefs.h ${D}/${includedir}
        install -m 0644 ${S}/bcmdrivers/broadcom/net/wl/${WLIMPL_DIR}/main/src/shared/bcmwifi/include/bcmwifi_channels.h ${D}/${includedir}
        install -m 0644 ${S}/bcmdrivers/broadcom/net/wl/${WLIMPL_DIR}/main/src/include/bcmdefs.h ${D}/${includedir}
    fi
}
