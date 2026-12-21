#------------------------------------------------------
# Additional for RDKM
#------------------------------------------------------

IMAGE_INSTALL:append = " kernel kernel-modules"
#in the rdk-generic-broadband-image / do_rootfs, the utopia package
#will refuse to install is the file system is read-only
#in meta-cmf-raspberrypi/conf/distro/include/rdk-rpi.inc it is removed, 
#so we remove it too for the time being, possible that rdk-central will fix it.
IMAGE_FEATURES_remove = "read-only-rootfs"


# android-tools-native for make_ext4fs
# squashfs-tools-native for mksquashfs
# mtd-utils-native for nand and emmc
# lzop-native for lzop
# u-boot-tools-native for mkimage, mkenvimage, dumpimage and fit_check_sign
# dtc-native for dtc
DEPENDS += "android-tools-native"
DEPENDS += "squashfs-tools-native mtd-utils-native lzop-native"
DEPENDS += "u-boot-tools-native"
DEPENDS += "dtc-native"
DEPENDS += "bcm-config bcm-bootloader ngbca bcm-userspace bcm-image-files"

ROOTFS_POSTPROCESS_COMMAND += "do_bcm_preparations; "
do_bcm_preparations() {
    echo "enter do_bcm_preparations"
    # ${S} is not used by original image recipe
    # here to make sure it is created
    mkdir -p ${S}
    # get the profile, 968880GOV_RDK_TR104v2
    # the buildFS script need to read the profile definitions related to flash config and others
    rsync -a ${RECIPE_SYSROOT}/bcm-config/ ${S}

    # get bcm-image-files
    rsync -a ${RECIPE_SYSROOT}/bcm_image_basefiles/ ${S}

    # get bootloaders
    rsync -a ${RECIPE_SYSROOT}/bootloaders ${S}
    mkdir -p ${S}/bootloaders/obj/atf
    # get optee
    if [ "${BCM_OPTEE}" = "y" ]; then
        rsync -a ${RECIPE_SYSROOT}/secureos ${S}
        mkdir -p ${S}/bootloaders/obj/optee
    fi

    # tools under bootlaoder
    # mkenvimg, mkimage, fit_check_sign and dumpimage is built inside bootloader in bdk.
    # in rdk, uboot tools is built seperately with u-boot-tools-native recipe.
    # we have u-boot-tools-native recipe to built these tools with bcasdk code source.
    mkdir -p ${S}/bootloaders
    mkdir -p ${S}/bootloaders/obj/uboot/tools
    ln -s ${RECIPE_SYSROOT_NATIVE}/usr/bin/mkenvimage ${S}/bootloaders/obj/uboot/tools/
    ln -s ${RECIPE_SYSROOT_NATIVE}/usr/bin/mkimage ${S}/bootloaders/obj/uboot/tools/
    ln -s ${RECIPE_SYSROOT_NATIVE}/usr/bin/fit_check_sign ${S}/bootloaders/obj/uboot/tools/
    ln -s ${RECIPE_SYSROOT_NATIVE}/usr/bin/dumpimage ${S}/bootloaders/obj/uboot/tools/

    # hostTools
    # lzop is built from lzop-native with 1.04 version which is same as bcasdk hostTools lzop version.
    mkdir -p ${S}/hostTools/local_install
    ln -s ${RECIPE_SYSROOT_NATIVE}/usr/bin/lzop ${S}/hostTools/local_install/lzop
    # mtd-utils is built from mtd-utils-native
    mkdir -p ${S}/hostTools/mtd-utils
    ln -s ${RECIPE_SYSROOT_NATIVE}/usr/sbin/ubinize ${S}/hostTools/mtd-utils/ubinize

    # necessary files when build image
    cp ${RECIPE_SYSROOT}/bcm-config/.last_profile ${S}/
    # Restore etc/init.d from bcm_userspace/ where they were hidden from Yocto sysvinit cleanup
    rsync -a ${RECIPE_SYSROOT}/bcm_userspace/init.d ${WORKDIR}/rootfs/etc/

    # this is to take the ngbca(virtual kernel) results from
    # rootfs to profile dir to facilitate the rootfs and image generation.
    mkdir -p ${S}/bootloaders/obj/binaries/linux/
    mkdir -p ${S}/targets/${BRCM_SOC_PROFILE}
    rsync -a ${RECIPE_SYSROOT}/bcm_linux_images/vmlinux.bin ${S}/targets/${BRCM_SOC_PROFILE}/ 
    rsync -a ${RECIPE_SYSROOT}/bcm_linux_images/kernel ${S}/

    # manipulate the rootfs files
    # this step will add/delete/modify the rootfs files, should be inside do_rootfs task
    cd ${S}/targets/; \
    PROFILE_DIR=${S}/targets/${BRCM_SOC_PROFILE}  PROFILE=${BRCM_SOC_PROFILE}  TARGETS_DIR=${S}/targets/ \
    TARGET_FS=${WORKDIR}/rootfs \
    ./rdkbfs/build_rdkb_rootfs

    # generate GIT_COMMIT_LIST.txt to record the kernel and uboot git commit
    if [ -f ${RECIPE_SYSROOT}/bootloaders/repo_info.txt ]; then
        echo uboot > ${WORKDIR}/rootfs/etc/GIT_COMMIT_LIST.txt
        cat ${RECIPE_SYSROOT}/bootloaders/repo_info.txt >> ${WORKDIR}/rootfs/etc/GIT_COMMIT_LIST.txt
    else
        echo > $TARGETS_DIR/$ROOTFS/etc/GIT_COMMIT_LIST.txt
    fi
    if [ -f ${RECIPE_SYSROOT}/bcm_linux_images/repo_info.txt ]; then
        echo kernel >> ${WORKDIR}/rootfs/etc/GIT_COMMIT_LIST.txt
        cat ${RECIPE_SYSROOT}/bcm_linux_images/repo_info.txt >> ${WORKDIR}/rootfs/etc/GIT_COMMIT_LIST.txt
    fi
}

# call buildROOTFS
fakeroot do_build_rootfs() {
    echo "enter buildROOTFS"

    cd ${S}/targets/; \
    PROFILE_DIR=${S}/targets/${BRCM_SOC_PROFILE}  PROFILE=${BRCM_SOC_PROFILE}  TARGETS_DIR=${S}/targets/ \
    TARGET_FS=${WORKDIR}/rootfs HOSTTOOLS_DIR=${WORKDIR}/recipe-sysroot-native/usr/sbin \
     MKSQUASHFS_ALL_ROOT="no" \
    ./buildROOTFS
}

addtask do_build_rootfs after do_rootfs before do_image_qa
do_build_rootfs[nostamp] = "1"

do_build_image() {
    cd ${S}/

    # for libssl.so
    export LD_LIBRARY_PATH=${RECIPE_SYSROOT_NATIVE}/usr/lib:$LD_LIBRARY_PATH

    PROFILE_DIR=${S}/targets/${BRCM_SOC_PROFILE} PROFILE_FILE=${S}/targets/${BRCM_SOC_PROFILE}/${BRCM_SOC_PROFILE} \
    make -f build/make.rdkbimage prepare_linux_image

    PROFILE_DIR=${S}/targets/${BRCM_SOC_PROFILE} PROFILE_FILE=${S}/targets/${BRCM_SOC_PROFILE}/${BRCM_SOC_PROFILE} \
    make -f build/make.rdkbimage image_linux
}

addtask do_build_image after do_build_rootfs before do_image_qa
do_build_image[nostamp] = "1"

