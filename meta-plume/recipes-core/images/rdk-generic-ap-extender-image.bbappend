#IMAGE_INSTALL:append = " plume-pfa"
#IMAGE_INSTALL += "plume-pfa-profiles"
#IMAGE_INSTALL += "${@'plume-pfa-bootstrap' if d.getVar('PFA_BOOTSTRAP') else ''}"
IMAGE_INSTALL:append = " tcpreplay"
IMAGE_INSTALL:append = " nftables"

# Plume obuspa plugin (trust store / client cert vendor hooks), loaded by
# usp-pa.service via --plugin, configured through /etc/config/pfa/usp-pa/*.env.
# Only useful where the USP agent itself is installed (DISTRO_FEATURES usppa),
# which holds for both the gateway and the ap-extender builds.
IMAGE_INSTALL:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'usppa', 'usp-pa-vendor-plume', '', d)}"

# CORE-1869 / CORE-2354: Fix sysupgrade tarball for BananaPi R4
# (single-slot SD card, p3=FAT/p4=ext4):
# - Use ext4 rootfs (not squashfs) as the 'root' member
# - Add 'dtb' member so platform.sh can write the DTB to p3 alongside fitImage
#
# Scoped via the shared 'bpi4' override so both the gateway image and the
# AP-extender image (symlink bbappend from CORE-2601) get a usable
# *-sysupgrade.bin.  Previously the MACHINE case matched only the gateway,
# leaving the extender with a squashfs-only tarball that platform.sh rejects.
do_filogic_gen_image:append_bpi4() {
    if ${@bb.utils.contains('DISTRO_FEATURES','sdmmc','true','false',d)}; then
        local board_dir="${IMGDEPLOYDIR}/sysupgrade-${PN}-${MACHINE}"
        # DTB is deployed as basename (without mediatek/ prefix)
        local dtb_name=$(basename "${KERNEL_DEVICETREE_mt7988_bpi4_sd}")
        local dtb="${DEPLOY_DIR_IMAGE}/${dtb_name}"
        local kernel="${DEPLOY_DIR_IMAGE}/fitImage"
        local rootfs_ext4="${IMGDEPLOYDIR}/${PN}-${MACHINE}.ext4"

        [ -f "${rootfs_ext4}" ] || bbfatal "sysupgrade: missing ext4 rootfs ${rootfs_ext4}"
        [ -f "${dtb}" ] || bbfatal "sysupgrade: missing DTB ${dtb}"
        [ -f "${kernel}" ] || bbfatal "sysupgrade: missing fitImage ${kernel}"

        # Upstream do_filogic_gen_image only seeds board_dir when
        # kernel_in_ubi is set; recreate it here so the post-process is
        # self-contained for the SD single-slot layout.
        mkdir -p "${board_dir}"
        cp "${kernel}" "${board_dir}/kernel"
        cp "${rootfs_ext4}" "${board_dir}/root"
        cp "${dtb}" "${board_dir}/dtb"

        # Rebuild the tarball.  No sidecar files (.md5sum, .sha256sum,
        # .manifest, .testdata.json) are produced for *-sysupgrade.bin by
        # any task in this image pipeline (verified by listing
        # DEPLOY_DIR_IMAGE), so overwriting the .bin alone is sufficient.
        # If a future change starts producing such sidecars, regenerate
        # them here.
        rm -f "${DEPLOY_DIR_IMAGE}/${PN}-${MACHINE}-sysupgrade.bin"
        cd "${IMGDEPLOYDIR}"
        tar cvf "${PN}-${MACHINE}-sysupgrade.bin" "sysupgrade-${PN}-${MACHINE}"
        mv "${PN}-${MACHINE}-sysupgrade.bin" "${DEPLOY_DIR_IMAGE}/"
        echo "sysupgrade: packed ext4 root + DTB (${dtb_name}) for ${MACHINE}"
    fi
}

# LXC container role-based capability support
IMAGE_INSTALL:append = " cthulhu-capabilities tr181-usermanagement"
