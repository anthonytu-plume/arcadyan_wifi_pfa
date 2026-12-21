#for epon userspace
#leave the libs still in bcm-userspace bbfile
#SRC_URI += "file://userspace/private/libs/bcm_generic_epon_hal;subdir=source"
#SRC_URI += "file://userspace/private/libs/eponsdk;subdir=source"
#SRC_URI += "file://userspace/private/libs/mdm_cbk_epon;subdir=source"
#SRC_URI += "file://userspace/private/libs/mdm2_epon;subdir=source"
#SRC_URI += "file://userspace/private/libs/mdm_cli_epon;subdir=source"
SRC_URI += "file://userspace/private/apps/eponapp;subdir=source"
SRC_URI += "file://userspace/private/apps/epon_mdmcli;subdir=source"

SRC_URI += "file://userspace/private/apps/eponctl;subdir=source"
SRC_URI += "file://userspace/private/libs/eponctl;subdir=source"

SRC_URI += "file://userspace/private/apps/eponoamportloopdetect;subdir=source"

#for nftables
SRC_URI += "file://userspace/gpl/libs/libnftnl;subdir=source"
SRC_URI += "file://userspace/gpl/apps/nftables;subdir=source"

do_install:append () {
    # Consumer SDK: EPON libraries and binaries may be absent from fs.build/fs.install
    if [ "${BCASDK_CONSUMER}" = "1" ]; then
        set +e
    fi
    # Install all the headers/apps/libs associated with EPON into sysroots
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.build/private/lib/libbcm_generic_epon_hal.so ${D}/${base_libdir}
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.build/private/lib/libeponsdk.so ${D}/${base_libdir}
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.build/private/lib/libmdm_cbk_epon.so ${D}/${base_libdir}
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.build/private/lib/libmdm2_epon.so ${D}/${base_libdir}
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.build/private/lib/libmdm_cli_epon.so ${D}/${base_libdir}

    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/eponapp ${D}/${base_bindir}
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/epon_mdmcli ${D}/${base_bindir}
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/eponctl ${D}/${base_bindir}

    if [[ -e "${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/gpl/libnftnl.so" ]]; then
        cp -a --no-preserve=ownership ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/gpl/libnftnl.so* ${D}/${base_libdir}
        cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/nft ${D}/${base_bindir}
    fi
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.build/bcmdrivers/include/bcm_epon_cfg.h ${D}/${includedir}
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.build/bcmdrivers/include/bcm_epon_common.h ${D}/${includedir}
    if [ "${BCASDK_CONSUMER}" = "1" ]; then
        set -e
    fi
}
