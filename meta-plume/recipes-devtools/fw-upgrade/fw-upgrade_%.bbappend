FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# CORE-1869: BananaPi R4 single-slot SD-card upgrade logic.
# - platform.sh writes fitImage/DTB to p3 and ext4 rootfs to p4.
#   NOTE: FILESEXTRAPATHS:prepend alone is NOT sufficient here.  With
#   DISTRO_FEATURES=kernel6-6 the upstream do_install installs
#   platform_v2.sh AS /lib/upgrade/platform.sh (the upstream file is
#   renamed at install time), so dropping our own copy of platform.sh
#   into files/ would never get picked up.  Override explicitly in
#   do_install:append below.
# - 0001-stage-image-in-ramdisk-before-supivot.patch adds
#   'install_file $IMAGE' in switch_to_ramfs() so the upgrade image
#   survives the supivot.  The upstream recipe sets S = ${WORKDIR}, so
#   bitbake's standard do_patch applies the patch in-place against the
#   unpacked sysupgrade and sysupgrade_v2 scripts; no extra task glue.
# - The DTB basename is recorded in /lib/upgrade/bpi-r4-dtb-name (derived
#   from KERNEL_DEVICETREE_mt7988_bpi4_sd in the machine conf) so
#   platform.sh has a single source of truth and does not need to be
#   patched per board.
#
# Scoped to the shared 'bpi4' MACHINEOVERRIDE (set by
# filogic880-*-bpi-r4.conf for both bananapi4-rdk-broadband and
# bananapi4-rdk-broadband-ap-extender).  CORE-2179 originally used the
# gateway MACHINE name only; the extender then kept the upstream
# platform.sh and could not sysupgrade the single-slot SD layout
# (CORE-2354).  Other machines build the upstream fw-upgrade recipe
# unchanged.
SRC_URI:append_bpi4 = " \
    file://platform.sh \
    file://0001-stage-image-in-ramdisk-before-supivot.patch \
"

do_install:append_bpi4() {
    # Ensure the target directory exists before writing into it; do not rely
    # on the upstream do_install having already created /lib/upgrade.
    install -d ${D}/lib/upgrade

    # Overwrite the upstream-installed /lib/upgrade/platform.sh (which is
    # actually the renamed platform_v2.sh under kernel6-6) with our
    # BPI-R4-specific implementation.
    install -m 0755 ${WORKDIR}/platform.sh ${D}/lib/upgrade/platform.sh

    # Single source of truth for the DTB basename used by platform.sh.
    # Evaluated at recipe-parse time, so the value is baked into the
    # do_install shell function and tracked by the recipe signature.
    echo "${@os.path.basename(d.getVar('KERNEL_DEVICETREE_mt7988_bpi4_sd') or '')}" \
        > ${D}/lib/upgrade/bpi-r4-dtb-name
}
