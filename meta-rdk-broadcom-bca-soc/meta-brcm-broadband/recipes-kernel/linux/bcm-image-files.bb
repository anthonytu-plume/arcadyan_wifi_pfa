DESCRIPTION = "BCA source files and tools for image build"
LICENSE = "CLOSED"

FILESEXTRAPATHS:prepend := "${RDK_ROOT_PATH}/${BCASDK_DIR}:"
S = "${WORKDIR}/source"

SRC_URI += "file://targets/keys/;subdir=source"
SRC_URI += "file://targets/smc/;subdir=source"
SRC_URI += "file://targets/pakl/;subdir=source"
SRC_URI += "file://targets/buildROOTFS;subdir=source"
SRC_URI += "file://targets/buildFS_COMM;subdir=source"
SRC_URI += "file://targets/rdkbfs/;subdir=source"
SRC_URI += "file://targets/buildFS_common_funcs;subdir=source"
SRC_URI += "file://targets/image_version.sh;subdir=source"
SRC_URI += "file://version.make;subdir=source"
# Consumer SDK: patch.version is not included in the sanitized tarball
SRC_URI += "${@'file://patch.version;subdir=source' if not d.getVar('BCASDK_CONSUMER') else ''}"
SRC_URI += "file://make.common;subdir=source"
SRC_URI += "file://build;subdir=source"
SRC_URI += "file://bootloaders/build;subdir=source"
SRC_URI += "file://hostTools/PerlLib;subdir=source"
SRC_URI += "file://hostTools/imagetools;subdir=source"


FILES:${PN}-dev = " /bcm_image_basefiles "
SYSROOT_DIRS += "/bcm_image_basefiles "


do_install () {
    # install image base files
    install -d ${D}/bcm_image_basefiles
    cp -a --no-preserve=ownership ${S}/* ${D}/bcm_image_basefiles
}
