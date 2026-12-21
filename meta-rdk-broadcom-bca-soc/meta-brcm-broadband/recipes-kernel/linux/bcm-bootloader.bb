DESCRIPTION = "BCA bootloaders"
LICENSE = "CLOSED"

# Bootloader is machine-specific
PACKAGE_ARCH = "${MACHINE_ARCH}"

# Skip architecture QA check for mixed-mode - bootloader is built with aarch64 toolchain
# but the build system expects arm binaries
INSANE_SKIP:mixed-mode = "arch"

DEPENDS += "gcc-runtime openssl-native bison-native zlib util-linux-libuuid "
DEPENDS += "pkgconfig-native util-linux-libuuid-native" 
PKG_CONFIG_PATH_ADD="${PKG_CONFIG_PATH}:/usr/lib/x86_64-linux-gnu/pkgconfig"


DEPENDS =+ "bcm-config"

FILESEXTRAPATHS:prepend := "${RDK_ROOT_PATH}/${BCASDK_DIR}:"
S = "${WORKDIR}/source"
# Consumer SDK: release/maketargets is not included in the sanitized tarball
SRC_URI += "${@'file://release/maketargets;subdir=source' if not d.getVar('BCASDK_CONSUMER') else ''}"
SRC_URI += "file://shared/;subdir=source"
SRC_URI += "file://build/;subdir=source"
SRC_URI += "file://targets/;subdir=source"
SRC_URI += "file://patches/;subdir=source"
SRC_URI += "file://hostTools/;subdir=source"
SRC_URI += "file://Makefile;subdir=source"
SRC_URI += "file://make.common;subdir=source"
SRC_URI += "file://make.toolchain;subdir=source"
SRC_URI += "file://make.wlan;subdir=source"
SRC_URI += "file://make.voice;subdir=source"
SRC_URI += "file://version.make;subdir=source"
SRC_URI += "file://bootloaders/;subdir=source"

#note that PKG_CONFIG_DIR and PKG_CONFIG_PATH are set to recipe-sysroot/usr/lib/pkgconfig by bitbake

# optee
SRC_URI += "${@ \
    'file://secureos/;subdir=source' if \
    d.getVar('BCM_OPTEE') == 'y' \
    else '' \
}"

#bootloader does not need any of the rdp source/include
SRC_URI += "file://200-rdp-unneeded.patch"

do_configure[postfuncs] = ""

do_configure () {
    #make PROFILE=96856GWOV V=1 BRCM_MAX_JOBS=1 headers_install rdp_link
    rsync -a ${RECIPE_SYSROOT}/bcm-config/ ${S}
}

do_compile () {
    # calling with 'env -i',  maybe related to LINUX_COMPILER defined linux-5.15/include/generated/compile.h
    #PREBUILD_DONE=y  will mask hosttools_common which  cmplzma is built
	
	#kernel, bcmdrivers and bootloader can call make directly because they use
	#the broadcom kernel toolchain, but the RDK.arch requires callling defining 
	#where is the alternate toolchain location and sysroot
    #env -i PATH=$PATH make GCC6="${GCC6_COMPILER}" 
    #    PROFILE=96856O \
    #    recipe_bootloader
	
	#in this version, cmplzma is still build in this recipe
	
    env -i \
    GCC6="${GCC6_COMPILER}" \
    BRCM_ALT_TOOLCHAIN_BASE=${WORKDIR} \
    PATH=$PATH \
    RDKB_BCALINUX_SYSROOT=${WORKDIR}/recipe-sysroot \
    make -C ${S} \
    BRCM_MAX_JOBS=  V=  FORCE=1 \
    PKG_CONFIG_PATH=${PKG_CONFIG_PATH_ADD} PROFILE=${BRCM_SOC_PROFILE} \
	recipe_bootloader
}

FILES:${PN}-dev += "/bootloaders"
SYSROOT_DIRS += "/bootloaders"

FILES:${PN} = "${@bb.utils.contains('BCM_OPTEE', 'y', '${base_libdir}/optee_armtz', '', d)}"
FILES:${PN}-dev += "${@bb.utils.contains('BCM_OPTEE', 'y', '/secureos', '', d)}"
SYSROOT_DIRS += "${@bb.utils.contains('BCM_OPTEE', 'y', '/secureos', '', d)}"

do_install () {
    install -d ${D}/bootloaders/obj
    install -d ${D}/bootloaders/armtf
    install -d ${D}/bootloaders/obj/uboot/tpl

    # for image_linux
    cp -a --no-preserve=ownership ${S}/bootloaders/obj/binaries ${D}/bootloaders/obj/
    install -m 0644 ${S}/bootloaders/obj/.last_options ${D}/bootloaders/obj/
    cp -a --no-preserve=ownership ${S}/bootloaders/obj/uboot/dts ${D}/bootloaders/obj/uboot/
    install -m 0644 ${S}/bootloaders/armtf/armtf.bin ${D}/bootloaders/armtf/

    find ${S}/bootloaders/obj/uboot -maxdepth 1 -type f -exec install -m 0644 {} ${D}/bootloaders/obj/uboot/ \;
    find ${S}/bootloaders/obj/uboot/tpl -maxdepth 1 -type f -exec install -m 0644 {} ${D}/bootloaders/obj/uboot/tpl/ \;
    # for smc_spl
    install -d ${D}/bootloaders/obj/smc_spl
    if [ -d "${S}/bootloaders/obj/smc_spl" ]; then
        find ${S}/bootloaders/obj/smc_spl -maxdepth 1 -type f -exec install -m 0644 {} ${D}/bootloaders/obj/smc_spl/ \;
    fi
    # for nand_spl
    install -d ${D}/bootloaders/obj/nand_spl/spl
    if [ -d "${S}/bootloaders/obj/nand_spl/spl" ]; then
        find ${S}/bootloaders/obj/nand_spl/spl -maxdepth 1 -type f -exec install -m 0644 {} ${D}/bootloaders/obj/nand_spl/spl/ \;
    fi
    # for emmc_spl
    install -d ${D}/bootloaders/obj/emmc_spl/spl
    if [ -d "${S}/bootloaders/obj/emmc_spl/spl" ]; then
        find ${S}/bootloaders/obj/emmc_spl/spl -maxdepth 1 -type f -exec install -m 0644 {} ${D}/bootloaders/obj/emmc_spl/spl/ \;
    fi
    install -m 0644 ${S}/bootloaders/Makefile ${D}/bootloaders/

    # for optee
    if [ "${BCM_OPTEE}" = "y" ]; then
        install -d ${D}/secureos/optee
        cp -a --no-preserve=ownership ${S}/secureos/optee/tee.bin ${D}/secureos/optee/
        install -d ${D}/${base_libdir}/optee_armtz
        if [[ -d "${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/optee_armtz" ]]; then
            cp -a --no-preserve=ownership ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/optee_armtz/* \
            ${D}/${base_libdir}/optee_armtz
        fi
    fi

    # install repo_info.txt
    find ${S}/bootloaders/ -name repo_info.txt -exec install -m 0644 {} ${D}/bootloaders/ \;
}

