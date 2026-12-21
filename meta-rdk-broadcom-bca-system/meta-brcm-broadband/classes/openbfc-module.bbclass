# Broadcom OpenBFC module helper bbclass

# Additional dependency
DEPENDS += "virtual/kernel"

# inherit module.bbclass
inherit module

# EXTRA_OEMAKE configuration
EXTRA_OEMAKE += "ARCH=${ARCH}"
EXTRA_OEMAKE += "CROSS_COMPILE=${TARGET_PREFIX}"
EXTRA_OEMAKE += "EXTMODDIR=${WORKDIR}/${OPENBFC_SDK_BASE_DIR}/rg_apps/bcmdrivers/broadcom"
EXTRA_OEMAKE += "-C ${STAGING_KERNEL_DIR}"
EXTRA_OEMAKE += "M=${B}"

# OpenBFC post-unpack
do_openbfc_postunpack() {
    # rg_apps modification
    if [ -d "${WORKDIR}/${OPENBFC_SDK_BASE_DIR}/rg_apps" ]; then
        # Untar runner driver source package, if necessary
        OPENBFC_RUNNER_DIR="${WORKDIR}/${OPENBFC_SDK_BASE_DIR}/rg_apps/bcmdrivers/broadcom/runner"
        if [ ! -d "${OPENBFC_RUNNER_DIR}/drivers" ] && [ -f "${OPENBFC_RUNNER_DIR}/rdp_cable.tar.gz" ]; then
            tar xzf ${OPENBFC_RUNNER_DIR}/rdp_cable.tar.gz -C ${OPENBFC_RUNNER_DIR}
        fi
    fi
}
addtask do_openbfc_postunpack after do_unpack do_copy_brcmexternalsrc before do_patch

# Update KBUILD_EXTRA_SYMBOLS variable
# module bbclass doesn't set KBUILD_EXTRA_SYMBOLS variable correctly, because Broadcom doesn't use kernel-module-* recipe name pattern.
# The new KBUILD_EXTRA_SYMBOLS_DEPENDS variable should be defined in each kernel module's recipe.
# For example, KBUILD_EXTRA_SYMBOLS_DEPENDS = "broadcom-rgdriver"
KBUILD_EXTRA_SYMBOLS_DEPENDS ?= ""
python __anonymous () {
    extra_symbols_depends = d.getVar('KBUILD_EXTRA_SYMBOLS_DEPENDS', True) or ''
    new_extra_symbols = d.getVar('KBUILD_EXTRA_SYMBOLS', True) or ''
    for dep in extra_symbols_depends.split():
        new_extra_symbols += " " + "${STAGING_INCDIR}/" + dep + "/Module.symvers"
    d.setVar('KBUILD_EXTRA_SYMBOLS', new_extra_symbols)
}