DESCRIPTION = "BCA Linux Kernel"
LICENSE = "CLOSED"

inherit kernel
#include linux-yocto.inc

#S = "${STAGING_KERNEL_DIR}"

PROVIDES += "virtual/kernel"

#SRC_URI="git://git.kernel.org/pub/scm/linux/kernel/git/stable/linux-stable.git"
#SRCREV:pn-vanilla="${AUTOREV}"
#SRCREV:pn-vanilla="5.15.161"

SRC_URI="https://cdn.kernel.org/pub/linux/kernel/v5.x/linux-5.15.161.tar.xz"
SRC_URI[sha256sum] = "d629f78680dc4b65e3d78b61406fb7757b960c83c206e63ad8c2606b3e3c474c"
SRC_URI+="file://defconfig"

do_configure[prefuncs] += "kernel_do_configure"

S = "${WORKDIR}/linux-5.15.161"
B = "${S}"

#from linux.inc
#meta-openembedded/meta-oe/recipes-kernel/linux/linux.inc
do_install:append() {
    oe_runmake headers_install INSTALL_HDR_PATH=${D}${exec_prefix}/src/linux-${KERNEL_VERSION} ARCH=$ARCH
}

PACKAGES =+ "kernel-headers"
FILES:kernel-headers = "${exec_prefix}/src/linux*"

#https://docs.yoctoproject.org/4.0.17/singleindex.html#using-headers-to-interface-with-devices
#this will generate kernel-headers*.ipk, includes headers but not Module.symvers
#dpkg -c ./tmp/work/brcm968360GW-rdk-linux/vanilla/1.0-r0/deploy-ipks/brcm968360GW/kernel-headers_1.0-r0_brcm968360GW.ipk

#Recipes that rely on the kernel source code and do not inherit the module classes might need 
#to add explicit dependencies on the do_shared_workdir kernel task, for example:
#do_configure[depends] += "virtual/kernel:do_shared_workdir"

#https://docs.yoctoproject.org/4.0.17/singleindex.html#incorporating-out-of-tree-modules
#for external module, see mod_hello. If the kernel source and build directory are the same, 
#need to mrproper (lean some artifacts for external build), pre configure
#this is done in make-mod-scripts.bbappend
#make -C ${STAGING_KERNEL_DIR} ARCH=arm64 mrproper
#https://www.kernel.org/doc/html/latest/kbuild/modules.html?highlight=modules%20symvers
#

# This recipe is build under tmp/work/brcm968360GW-rdk-linux (the machine name).
# In this configuration, the kernel tar will be extrated into WORKDIR/linux-5.15.161.
# The kernel class will move the source direcotry to tmp/work-shared/brcm968360GW/kernel-source/
# and set a soft link from the WORKDIR to it
# linux-5.15.161 -> /home/builder/rdk/build-brcm968360GW/tmp/work-shared/brcm968360GW/kernel-source
#
# the build directory is naturally WORKDIR/build, but here it set to built in place.
#
# a kernel build requiers a .config. Here it is fetched 'defconfig' and copied to the kernel source directory.
#
# STAGING_KERNEL_DIR="/home/builder/rdk/build-brcm968360GW/tmp/work-shared/brcm968360GW/kernel-source"
# STAGING_KERNEL_BUILDDIR="/home/builder/rdk/build-brcm968360GW/tmp/work-shared/brcm968360GW/kernel-build-artifacts"
# After the build, kernel-build-artifacts will have the some of the kernel build product 
# ll tmp/work-shared/brcm968360GW/kernel-build-artifacts/
#total 7.7M
#drwxr-xr-x 5 builder bca_all 4.0K Jun 30 07:23 .
#drwxr-xr-x 4 builder bca_all 4.0K Jun 30 07:22 ..
#drwxr-xr-x 3 builder bca_all 4.0K Jun 30 07:22 arch
#-rw-r--r-- 1 builder bca_all 246K Jun 30 07:22 .config
#drwxr-xr-x 4 builder bca_all 4.0K Jun 30 07:22 include
#-rw-r--r-- 1 builder bca_all    9 Jun 30 07:22 kernel-abiversion
#-rw-r--r-- 1 builder bca_all 1.1M Jun 30 07:23 Module.symvers
#drwxr-xr-x 2 builder bca_all 4.0K Jun 30 07:23 scripts
#-rw-r--r-- 1 builder bca_all 6.5M Jun 30 07:22 System.map-5.15.161

#ll /home/builder/rdk/build-brcm968360GW/tmp/work/brcm968360GW-rdk-linux/vanilla/1.0-r0/deploy-vanilla/
#total 84M
#drwxr-xr-x  2 builder bca_all 4.0K Jun 30 07:24 .
#drwxr-xr-x 26 builder bca_all 4.0K Jun 30 07:24 ..
#-rw-r--r--  2 builder bca_all  52M Jun 30 07:24 modules--1.0-r0-brcm968360GW-20240630052132.tgz
#lrwxrwxrwx  2 builder bca_all   47 Jun 30 07:24 modules-brcm968360GW.tgz -> modules--1.0-r0-brcm968360GW-20240630052132.tgz
#lrwxrwxrwx  2 builder bca_all   47 Jun 30 07:24 vmlinux -> vmlinux--1.0-r0-brcm968360GW-20240630052132.bin
#-rw-r--r--  2 builder bca_all  33M Jun 30 07:24 vmlinux--1.0-r0-brcm968360GW-20240630052132.bin
#lrwxrwxrwx  2 builder bca_all   47 Jun 30 07:24 vmlinux-brcm968360GW.bin -> vmlinux--1.0-r0-brcm968360GW-20240630052132.bin
#
#this will have the kernel and modules individually packaged
#/home/builder/rdk/build-brcm968360GW/tmp/work/brcm968360GW-rdk-linux/vanilla/1.0-r0/deploy-ipks/
#
#this is an intermediate step. D=WORKDIR/image
#/home/builder/rdk/build-brcm968360GW/tmp/work/brcm968360GW-rdk-linux/vanilla/1.0-r0/image
#/home/builder/rdk/build-brcm968360GW/tmp/work/brcm968360GW-rdk-linux/vanilla/1.0-r0/package
#/home/builder/rdk/build-brcm968360GW/tmp/work/brcm968360GW-rdk-linux/vanilla/1.0-r0/packages-split/
