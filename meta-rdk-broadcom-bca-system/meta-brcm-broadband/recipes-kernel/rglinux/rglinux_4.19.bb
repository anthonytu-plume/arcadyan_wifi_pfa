DESCRIPTION = "Broadcom Linux Kernel"
SECTION = "kernel"
LICENSE = "GPLv2"

LIC_FILES_CHKSUM = "file://COPYING;md5=d7810fab7487fb0aad327b76f1be7cd7"

inherit kernel

DEPENDS += "xz-native bc-native lzop-native virtual/gettext"

# OPENBFC_KERNEL_SRC_URI should be defined in openbfc-*.inc configuration file.
SRC_URI = "${OPENBFC_KERNEL_SRC_URI}"

# Additional patches/files
SRC_URI += "file://brcm9${RGPLAT}_defconfig_${OPENBFC_VER}"
SRC_URI += "file://cgroups.cfg"
SRC_URI += "file://netfilter.cfg"
SRC_URI += "file://dummy_network.cfg"
SRC_URI += "file://bcm_netxl.cfg"
SRC_URI += "file://long_obj_list.patch"
SRC_URI += "file://dts_makefile_morty.patch"
SRC_URI += "file://0001-add-support-for-http-host-headers-cookie-url-netfilt.patch"

# OPENBFC version dependent patches
SRC_URI += "${@'file://SWRGROUTER-9962_morty.patch' if bb.utils.vercmp_string('${OPENBFC_VER}','19.1') <= 0 else ''}"
SRC_URI += "${@'file://SWRDKB-772_ethsw_proc.patch' if bb.utils.vercmp_string('${OPENBFC_VER}','19.2') == 0 else ''}"

S = "${WORKDIR}/${OPENBFC_KERNEL_BASE_DIR}"

# Kernel configuration
COMPATIBLE_HOST = "(arm).*"
IMAGENAME = "vmlinuz"
KERNEL_IMAGETYPE = "zImage"
KERNEL_DEFCONFIG = "brcm9${RGPLAT}_defconfig_${OPENBFC_VER}"

do_configure_prepend () {
    # copy desired defconfig so we pick it up for the real kernel_do_configure
    sh ${S}/scripts/kconfig/merge_config.sh -m ${WORKDIR}/${KERNEL_DEFCONFIG} `ls ${WORKDIR}/*.cfg 2>/dev/null`
    mv .config ${WORKDIR}/defconfig
}

KERNEL_CONFIG_COMMAND ?= "oe_runmake oldnoconfig || yes '' | oe_runmake oldconfig"

kernel_do_configure() {
    touch ${B}/.scmversion ${S}/.scmversion
    # Copy defconfig to .config if .config does not exist. This allows
    # recipes to manage the .config themselves in do_configure_prepend().
    if [ -f "${WORKDIR}/defconfig" ] && [ ! -f "${B}/.config" ]; then
        cp "${WORKDIR}/defconfig" "${B}/.config"
    fi
    eval ${KERNEL_CONFIG_COMMAND}
}

kernel_do_compile_append() {
    # compile dtb
    oe_runmake dtbs
    (cd ${B}/arch/arm/boot/dts && tar -czf ${WORKDIR}/rg.${RGPLAT}.dtb.tgz rg.3390*wvg*.dtb)
}

# Many scripts want to look in arch/$arch/boot for the bootable
# image. This poses a problem for vmlinux based booting. This
# task arranges to have vmlinux appear in the normalized directory
# location.
do_kernel_link_vmlinux() {
    if [ ! -d "${B}/arch/${ARCH}/boot" ]; then
        mkdir ${B}/arch/${ARCH}/boot
    fi
    cd ${B}/arch/${ARCH}/boot
    ln -sf ../../../vmlinux
}
addtask kernel_link_vmlinux after do_compile before do_install

# Install rglinux Kernel headers
FILES_kernel-dev += "${includedir}/${BPN}"
do_install_append() {
    install -d ${D}/${includedir}/${BPN}
    oe_runmake INSTALL_HDR_PATH=${D}/${includedir}/${BPN} headers_install
}
sysroot_stage_all_append() {
    sysroot_stage_dir ${D}/${includedir}/${BPN} ${STAGING_INCDIR}/${BPN}
}

# Deploy device tree and symbolic link
do_deploy_append() {
    # Deploy rg.${RGPLAT}.dtb.tgz
    cp ${WORKDIR}/rg.${RGPLAT}.dtb.tgz ${DEPLOYDIR}/

    # Add symbolic link for vmlinuz-${RGPLAT}
    ln -sf ${KERNEL_IMAGETYPE}-${KERNEL_IMAGE_BASE_NAME}.bin ${DEPLOYDIR}/vmlinuz-${RGPLAT}
}

RDEPENDS_kernel-base = ""
INHIBIT_PACKAGE_STRIP = "1"

# Broadcom firmware files are essential for Broadcom rglinux kernel.
# So we need to put them in kernel-base package instead of splitting them to kernel-firmware* packages.
PACKAGESPLITFUNCS_remove = "split_kernel_packages"
FILES_kernel-base += "/lib/firmware/brcm"
