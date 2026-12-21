
do_install:append:brcm963xxx () {
    # Consumer SDK: xDSL binaries and libraries may be absent from fs.install
    if [ "${BCASDK_CONSUMER}" = "1" ]; then
        set +e
    fi
    # Install bins/libs associated with the BCM963xxx into sysroots
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/xdslctl ${D}/${base_bindir}
    cp -d ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/adslctl ${D}/${base_bindir}
    cp -d ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/adsl ${D}/${base_bindir}
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/xtmctl ${D}/${base_bindir}
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/dsldiagd ${D}/${base_bindir}
    install -d ${D}/etc/init.d
    if [[ -e "${S}/targets/${BRCM_SOC_PROFILE}/fs.install/etc/init.d/switch.sh" ]]; then
        cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/etc/init.d/switch.sh ${D}/etc/init.d
    fi
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/dsl_mdmcli ${D}/${base_bindir}/dsl_mdmcli
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/dsl_ssk ${D}/${base_bindir}
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libbcm_generic_dsl_hal.so ${D}/${base_libdir}
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libmdm_cbk_dsl.so ${D}/${base_libdir}
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libmdm2_dsl.so ${D}/${base_libdir}
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libssk_util.so ${D}/${base_libdir}
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libxdslctl.so ${D}/${base_libdir}
    cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libxtmctl.so ${D}/${base_libdir}
    ln -sf libxtmctl.so ${D}/${base_libdir}/libatmctl.so
    if [ "${BCASDK_CONSUMER}" = "1" ]; then
        set -e
    fi
}
