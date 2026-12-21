SRC_URI:remove = "git://gitlab.com/u-boot/u-boot.git;protocol=https;branch=master"
SRC_URI:remove = "git://source.denx.de/u-boot/u-boot.git;protocol=https;branch=master"

FILESEXTRAPATHS:prepend := "${RDK_ROOT_PATH}/${BCASDK_DIR}/bootloaders:"
SRC_URI += "file://u-boot-2024.04"

S = "${WORKDIR}/u-boot-2024.04"
LICENSE = "CLOSED"

DEPENDS += "gnutls openssl util-linux swig-native"
