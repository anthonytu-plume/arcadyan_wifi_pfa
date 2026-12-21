# Broadcom OpenBFC SDK helper bbclass

# Additional dependency
DEPENDS += "virtual/kernel"
DEPENDS += "virtual/gettext"

# EXTRA_OEMAKE configuration
EXTRA_OEMAKE += "BRCM_CABLE=y"
EXTRA_OEMAKE += "BRCM_CHIP=${BRCM_CHIP}"
EXTRA_OEMAKE += "PROFILE=${RGPROFILE}"
EXTRA_OEMAKE += "PLAT=${RGPLAT}"
EXTRA_OEMAKE += "CROSS_COMPILE=${TARGET_PREFIX}"
EXTRA_OEMAKE += "LATTICE_TARGET=${LATTICE_TARGET}"
EXTRA_OEMAKE += "KERNEL_DIR=${STAGING_KERNEL_DIR}"
EXTRA_OEMAKE += "EXTRA_CFLAGS=-I${STAGING_INCDIR}/${PREFERRED_PROVIDER_virtual/kernel}/include"
EXTRA_OEMAKE += "NETSNMPDIR_INCLUDE=${STAGING_INCDIR}/net-snmp"
EXTRA_OEMAKE += "NETSNMPDIR_LIB=${STAGING_LIBDIR}"
EXTRA_OEMAKE += "RGAPPS_DIR=${WORKDIR}/${OPENBFC_SDK_BASE_DIR}/rg_apps"
EXTRA_OEMAKE += "MOCADIR_INCLUDE=${STAGING_INCDIR}/moca"
EXTRA_OEMAKE += "MOCADIR_LIB=${STAGING_LIBDIR}"
EXTRA_OEMAKE += "AR='${AR}'"
EXTRA_OEMAKE += "AS='${AS}'"
EXTRA_OEMAKE += "LD='${LD}'"
EXTRA_OEMAKE += "CC='${CC}'"
EXTRA_OEMAKE += "CXX='${CXX}'"
EXTRA_OEMAKE += "CPP='${CPP}'"
EXTRA_OEMAKE += "STRIP='${STRIP}'"
EXTRA_OEMAKE += "OBJCOPY='${OBJCOPY}'"
EXTRA_OEMAKE += "OBJDUMP='${OBJDUMP}'"
EXTRA_OEMAKE += "RANLIB='${RANLIB}'"
EXTRA_OEMAKE += "BRCM_COMMON_CFLAGS='-Os -fno-strict-aliasing -Werror -Wall -Darm -Wno-error=cpp -Wno-error=misleading-indentation -g -fPIC'"

# Disable parallel make
PARALLEL_MAKE = ""

# OpenBFC pre-unpack
do_unpack_prepend() {
    import os
    openbfc_dir = d.getVar('OPENBFC_SDK_BASE_DIR', True) or ''
    target_cleandirs = openbfc_dir + '/rootfs/config.arch '
    target_cleandirs += openbfc_dir + '/rootfs/linux '
    target_cleandirs += openbfc_dir + '/rg_apps/.config '
    target_cleandirs += openbfc_dir + '/rg_apps/kernel '
    for target_item in target_cleandirs.split():
        os.system('echo Removing ' + target_item)
        os.system('rm -rf ' + target_item)
}

# OpenBFC post-unpack
do_openbfc_postunpack() {
    # rootfs modification
    if [ -d "${WORKDIR}/${OPENBFC_SDK_BASE_DIR}/rootfs" ]; then
        # Create empty config.arch
        touch ${WORKDIR}/${OPENBFC_SDK_BASE_DIR}/rootfs/config.arch
        # Symbolic link to Yocto staging kernel
        rm -rf ${WORKDIR}/${OPENBFC_SDK_BASE_DIR}/rootfs/linux
        ln -s ${STAGING_KERNEL_DIR} ${WORKDIR}/${OPENBFC_SDK_BASE_DIR}/rootfs/linux
    fi
    # rg_apps modification
    if [ -d "${WORKDIR}/${OPENBFC_SDK_BASE_DIR}/rg_apps" ]; then
        # Copy the default RGPROFILE configuration
        cp -f ${WORKDIR}/${OPENBFC_SDK_BASE_DIR}/rg_apps/targets/${RGPROFILE}/${RGPROFILE} ${WORKDIR}/${OPENBFC_SDK_BASE_DIR}/rg_apps/.config
        # Symbolic link to Yocto staging kernel
        rm -rf ${WORKDIR}/${OPENBFC_SDK_BASE_DIR}/rg_apps/kernel
        mkdir -p ${WORKDIR}/${OPENBFC_SDK_BASE_DIR}/rg_apps/kernel
        ln -s ${STAGING_KERNEL_DIR} ${WORKDIR}/${OPENBFC_SDK_BASE_DIR}/rg_apps/kernel/linux
        # Untar runner driver source package, if necessary
        OPENBFC_RUNNER_DIR="${WORKDIR}/${OPENBFC_SDK_BASE_DIR}/rg_apps/bcmdrivers/broadcom/runner"
        if [ ! -d "${OPENBFC_RUNNER_DIR}/drivers" ] && [ -f "${OPENBFC_RUNNER_DIR}/rdp_cable.tar.gz" ]; then
            tar xzf ${OPENBFC_RUNNER_DIR}/rdp_cable.tar.gz -C ${OPENBFC_RUNNER_DIR}
        fi
    fi
}
addtask do_openbfc_postunpack after do_unpack do_copy_brcmexternalsrc before do_patch
