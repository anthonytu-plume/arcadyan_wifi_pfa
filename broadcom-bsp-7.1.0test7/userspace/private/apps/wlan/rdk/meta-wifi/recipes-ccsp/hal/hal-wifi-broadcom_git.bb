SUMMARY = "HAL for RDK CCSP components"
HOMEPAGE = "http://github.com/belvedere-yocto/hal"
LICENSE = "Apache-2.0"
LIC_FILES_CHKSUM = "file://../../LICENSE;md5=175792518e4ac015ab6696d16c4f607e"

python () {
    if d.getVar('BCASDK_CONSUMER'):
        d.setVar('LIC_FILES_CHKSUM',
                 'file://${COMMON_LICENSE_DIR}/Apache-2.0;md5=89aea4e17d99a7cacdbeed46a0096b10')
}

inherit wifi_util
FILESEXTRAPATHS_prepend := "${WLIMPL_PATH}/main/components/rdk/ccsp/hal:"

PROVIDES = "hal-wifi"
RPROVIDES_${PN} = "hal-wifi"

WLIMPL_DIR := "${@os.path.basename(d.getVar('WLIMPL_PATH'))}"

DEPENDS += " ${@bb.utils.contains('NGBCA_MODULAR_BB', 'y', " halinterface ngbca bcm-userspace"," virtual/kernel halinterface bcalinux",d)} "

BCALINUX_ROOT =  "${@bb.utils.contains('NGBCA_MODULAR_BB', 'y', d.getVar('BCASDK_ROOT',True), d.getVar('STAGING_KERNEL_DIR',True), d)}"
SRCREV_wifihal = "${AUTOREV}"
SRCREV_FORMAT = "wifihal"

PV = "${RDK_RELEASE}+git${SRCPV}"

S = "${WORKDIR}/wifi/source/wifi"

# Add flags to support mesh wifi if the feature is available.
CFLAGS_append = " ${@bb.utils.contains('DISTRO_FEATURES', 'meshwifi', '-DENABLE_FEATURE_MESHWIFI', '', d)}"
CFLAGS_append = " -I=${includedir}/ccsp "
CFLAGS_append = " -DBUILD_RDKWIFI -DRDK_BUILD -DBCA_CPEROUTER_RDK -DRDKB\
		 -DWPA3_PERSONAL_TRANSITION_AKM24_SUPPORTED \
		 -DWLAN_BCG_CM_LINUX -DWLAN_BCG_CM_RDKB \
		 -DRDKB_WLDM -DSKY_WLMNGR_SUPPORT_ENABLED \
		 -DWL11BE\
"
#CFLAGS_append = " ${@check_feature(d,"main/components/rdk/meta-rdk-broadcom-wifi/meta-brcm-wifi/recipes-ccsp/hal/hal-wifi-broadcom_git.bb", "-DWL11BE")}"


python () {
    #import os
    #if "KUDU_REL_17_10_157" in os.path.basename(d.getVar("WIFI_SOURCE_VER",True)) and  \
    # not "KUDU_REL_17_10_157_" in os.path.basename(d.getVar("WIFI_SOURCE_VER",True)) :
    #    d.setVar("CONDITIONAL_CFLAGS",' -DRDKB_LATTICELESS')
    #else:
    d.setVar("CONDITIONAL_CFLAGS",' -I${BCALINUX_ROOT}/bcmdrivers/broadcom/net/wl/${WLIMPL_DIR}/main/components/proto/include')
}

CFLAGS_append = "${@d.getVar('CONDITIONAL_CFLAGS',d,1)}"

CFLAGS_append = "${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', ' -DRDKB_ONE_WIFI -DRDKB_ONE_WIFI_PROD ', '', d)}"

CFLAGS_append = " -I.\
		 -I./core  \
		 -I./include  \
		 -I${BCALINUX_ROOT}/bcmdrivers/opensource/include/bcm963xx \
		 -I${BCALINUX_ROOT}/bcmdrivers/broadcom/include/bcm963xx\
		 -I${BCALINUX_ROOT}/shared/opensource/include/bcm963xx \
		 -I${BCALINUX_ROOT}/shared/broadcom/include/bcm963xx \
		 -I${BCALINUX_ROOT}/bcmdrivers/broadcom/net/wl/${WLIMPL_DIR}/main/src/include\
		 -I${BCALINUX_ROOT}/bcmdrivers/broadcom/net/wl/${WLIMPL_DIR}/main/src/wl/ppr/include\
		 -I${BCALINUX_ROOT}/bcmdrivers/broadcom/net/wl/${WLIMPL_DIR}/main/components/router/shared \
		 -I${BCALINUX_ROOT}/bcmdrivers/broadcom/net/wl/${WLIMPL_DIR}/main/components/wlioctl/include\
		 -I${BCALINUX_ROOT}/bcmdrivers/broadcom/net/wl/${WLIMPL_DIR}/main/components/proto/include\
		 -I${BCALINUX_ROOT}/bcmdrivers/broadcom/net/wl/${WLIMPL_DIR}/main/src/shared/bcmwifi/include \
		 -I${BCALINUX_ROOT}/userspace/private/libs/wlcsm/wifi_all/cmwifi/libs/wlcsm/include \
		 -I${BCALINUX_ROOT}/userspace/private/apps/wlan/components/apps/wldm \
"
CFLAGS_append = " -Wno-unused-variable -Wno-unused-function  -Wno-return-type  -Os  -fomit-frame-pointer -lgcc_s -fno-strict-aliasing -fPIC -Wall -DD11AC_IOTYPES -DPPR_API"

CFLAGS_append = " -DWIFI_HAL_VERSION_3"
LDFLAGS += " -ldl -lwldm  -lwldpd  -lrt -lcms_util -lcms_dal -lcms_msg -lbcm_flashutil \
            -lbcm_boardctl -lbcm_util  -lcrypt -lcms_core -ldl -lmdm_db \
            -lcms_qdm -lnanoxml -lpwrctl -lethswctl -lethctl \
            -lm -lbridgeutil -ltmctl -lbcmmcast -lwlsysutil -lmdm_cbk_wifi -lwlmdm -lstaged -ljansson \
            -lpthread -lnvram -lm -lshared -lbcm_flashutil -lbcm_boardctl -lgen_util -lsys_util -lwlcsm \
"

CFLAGS_append += " ${@bb.utils.contains('NGBCA_MODULAR_BB', 'y', " \
                -I${BCALINUX_ROOT}/bcmdrivers/broadcom/net/wl/${WLIMPL_DIR}/main/components/apps/wldm \
                -I${BCALINUX_ROOT}/bcmdrivers/broadcom/net/wl/${WLIMPL_DIR}/cmwifi/libs/wlcsm/include \
                ","",d)} "

LDFLAGS_append_brcm-rdpa = " -lbdmf -lrdpactl"

LDFLAGS += " ${@bb.utils.contains('BUILD_DSL', 'y', " -lxtmctl -lxdslctl -lmdm_cbk_wifi ","",d)} "
LDFLAGS += " ${@bb.utils.contains('BUILD_GPON', 'y', \
                             " -lgponctl -lomciutil -lomcipm_drv -lbcmipc ","",d)} "
LDFLAGS += " ${@bb.utils.contains('BUILD_EPONWAN', 'y', \
                             " -leponctl ","",d)} "

inherit autotools
PACKAGE_DEBUG_SPLIT_STYLE = "debug-without-src"

do_compile_prepend() {
    sed -i 's/-Wextra -Wall -Werror/-Wno-error=all/g' ${S}/Makefile.am
}

