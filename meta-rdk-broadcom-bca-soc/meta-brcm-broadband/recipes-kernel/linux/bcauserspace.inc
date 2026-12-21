install_rdpa_brcm-rdpa () {
    BCM_FSINSTALL_DIR="${S}/targets/${BRCM_SOC_PROFILE}/fs.install"
    #do something if brcm-rdpa is the machine overrides
    cp $BCM_FSINSTALL_DIR/lib/librdpactl.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libponsys.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libbdmf.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/bin/bdmf_shell ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/etc/rdpa_init.sh ${D}/etc
    cp $BCM_FSINSTALL_DIR/bin/bs ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/bsi ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/runner ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/runner_dump.sh ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/hw_accel_dump.sh ${D}/${base_bindir}
}

install_rdpa () {
#do nothing 
    echo "ok" > /dev/null
}

install_archer_brcm-archer () {
    BCM_FSINSTALL_DIR="${S}/targets/${BRCM_SOC_PROFILE}/fs.install"
    echo "install archer userspace files..."
    cp $BCM_FSINSTALL_DIR/lib/libarcher.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/bin/archerctl ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/archer ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/hw_accel_dump.sh ${D}/${base_bindir}
}

install_archer () {
#do nothing
    echo "ok" > /dev/null
}

install_crossbow_brcm-crossbow () {
    BCM_FSINSTALL_DIR="${S}/targets/${BRCM_SOC_PROFILE}/fs.install"
    echo "install crossbow userspace files..."
    cp $BCM_FSINSTALL_DIR/lib/libcrossbow.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/bin/crossbowctl ${D}/${base_bindir}
}

install_crossbow () {
#do nothing
    echo "ok" > /dev/null
}

install_bstorm () {
    BCM_FSINSTALL_DIR="${S}/targets/${BRCM_SOC_PROFILE}/fs.install"
    if [[ -e "$BCM_FSINSTALL_DIR/bin/bstorm_example" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/bstorm_example ${D}/${base_bindir}
        install -d ${D}/etc/model
        cp $BCM_FSINSTALL_DIR/etc/model/trivial.tflite ${D}/etc/model
    fi

    cp $BCM_FSINSTALL_DIR/lib/libbstorm_external_delegate.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libtensorflow-lite.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/bin/bstorm ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/etc/init.d/bstorm.sh ${D}/etc/init.d
    cp $BCM_FSINSTALL_DIR/bin/benchmark_model ${D}/${base_bindir}
}

install_optee() {
    BCM_FSINSTALL_DIR="${S}/targets/${BRCM_SOC_PROFILE}/fs.install"
    cp -a --no-preserve=ownership $BCM_FSINSTALL_DIR/lib/libteec.so* ${D}/${base_libdir}
    cp -a --no-preserve=ownership $BCM_FSINSTALL_DIR/lib/libckteec.so* ${D}/${base_libdir}
    cp -a --no-preserve=ownership $BCM_FSINSTALL_DIR/bin/teec_hello ${D}/${base_bindir}
    cp -a --no-preserve=ownership $BCM_FSINSTALL_DIR/bin/teec_sotp ${D}/${base_bindir}
    cp -a --no-preserve=ownership $BCM_FSINSTALL_DIR/bin/teec_sec_key ${D}/${base_bindir}
    cp -a --no-preserve=ownership $BCM_FSINSTALL_DIR/bin/tee-supplicant ${D}/${base_bindir}
    cp -a --no-preserve=ownership $BCM_FSINSTALL_DIR/bin/teec_pkcs ${D}/${base_bindir}
}

install_spdt() {
    BCM_FSINSTALL_DIR="${S}/targets/${BRCM_SOC_PROFILE}/fs.install"
    cp $BCM_FSINSTALL_DIR/lib/libbcm_spdt.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libspdsvc.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/bin/udp_spdt ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/speedsvc ${D}/${base_bindir}
}

install_powerctl() {
    BCM_FSINSTALL_DIR="${S}/targets/${BRCM_SOC_PROFILE}/fs.install"
    # Install Broadcom's powerctl components
    cp $BCM_FSINSTALL_DIR/lib/libpwrctl.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/bin/pwrctl ${D}/${base_bindir}
    cp -d $BCM_FSINSTALL_DIR/bin/pwr ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/pwrhelper ${D}/${base_bindir}
    if [[ -e "$BCM_FSINSTALL_DIR/bin/idlepwrd" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/idlepwrd ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/lib/libgponactmon.so" ]]; then
        cp $BCM_FSINSTALL_DIR/lib/libgponactmon.so ${D}/${base_libdir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/lib/librunneractmon.so" ]]; then
        cp $BCM_FSINSTALL_DIR/lib/librunneractmon.so ${D}/${base_libdir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/lib/libcoredvfsactexec.so" ]]; then
        cp $BCM_FSINSTALL_DIR/lib/libcoredvfsactexec.so ${D}/${base_libdir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/lib/libgponactexec.so" ]]; then
        cp $BCM_FSINSTALL_DIR/lib/libgponactexec.so ${D}/${base_libdir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/lib/libxrdpactexec.so" ]]; then
        cp $BCM_FSINSTALL_DIR/lib/libxrdpactexec.so ${D}/${base_libdir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/lib/libxlifrxoflwactmon.so" ]]; then
        cp $BCM_FSINSTALL_DIR/lib/libxlifrxoflwactmon.so ${D}/${base_libdir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/lib/libgpsmapi.so" ]]; then
        cp $BCM_FSINSTALL_DIR/lib/libgpsmapi.so ${D}/${base_libdir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/gpon_sbsctrl" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/gpon_sbsctrl ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/etc/init.d/disk.sh" ]]; then
        cp $BCM_FSINSTALL_DIR/etc/init.d/disk.sh ${D}/etc/init.d
        sed -i -e 's/rmmod -w/rmmod/g' ${D}/etc/init.d/disk.sh
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/etc/init.d/led.sh" ]]; then
        cp $BCM_FSINSTALL_DIR/etc/init.d/led.sh ${D}/etc/init.d
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/etc/init.d/spu_pwr.sh" ]]; then
        cp $BCM_FSINSTALL_DIR/etc/init.d/spu_pwr.sh ${D}/etc/init.d
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/etc/init.d/switch.sh" ]]; then
        cp $BCM_FSINSTALL_DIR/etc/init.d/switch.sh ${D}/etc/init.d
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/etc/init.d/thermal.sh" ]]; then
        cp $BCM_FSINSTALL_DIR/etc/init.d/thermal.sh ${D}/etc/init.d
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/etc/init.d/wol.sh" ]]; then
        cp $BCM_FSINSTALL_DIR/etc/init.d/wol.sh ${D}/etc/init.d
    fi
}

install_e2fsprogs() {
    BCM_FSINSTALL_DIR="${S}/targets/${BRCM_SOC_PROFILE}/fs.install"
    # Install Broadcom's e2fsprogs binaries
    # To test the binaries' existence since they are only available when BUILD_E2FSPROGS is enabled
    # By now 63178 does not compile EMMC arch, so for 63178, these binaries are not available
    if [[ -e "$BCM_FSINSTALL_DIR/bin/mke2fs" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/mke2fs ${D}/${base_bindir}
        cp -d $BCM_FSINSTALL_DIR/bin/mkfs.ext4 ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/e2fsck" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/e2fsck ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/resize2fs" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/resize2fs ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/dumpe2fs" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/dumpe2fs ${D}/${base_bindir}
    fi
}

install_dpi() {
    BCM_FSINSTALL_DIR="${S}/targets/${BRCM_SOC_PROFILE}/fs.install"
    cp $BCM_FSINSTALL_DIR/lib/libdpictl.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/bin/dpictl ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/dpid ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/tdts_rule_agent ${D}/${base_bindir}
    cp -P $BCM_FSINSTALL_DIR/bin/dpi ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/etc/rule.trf ${D}/etc/
    if [[ -e "$BCM_FSINSTALL_DIR/etc/sig.db" ]]; then
        cp $BCM_FSINSTALL_DIR/etc/sig.db ${D}/etc/
    fi
    cp -r $BCM_FSINSTALL_DIR/etc/dpi ${D}/etc/
    cp $BCM_FSINSTALL_DIR/etc/init.d/dpiinit.sh ${D}/etc/init.d/
    cp $BCM_FSINSTALL_DIR/lib/systemd/system/broadcom-dpi.service ${D}/${base_libdir}/systemd/system
}

install_voice() {
    BCM_FSINSTALL_DIR="${S}/targets/${BRCM_SOC_PROFILE}/fs.install"
    cp $BCM_FSINSTALL_DIR/bin/voice ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/lib/libbcm_voice_hal.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libmdm2_voice.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libmdm_cbk_voice.so ${D}/${base_libdir}
    if [[ -e "$BCM_FSINSTALL_DIR/lib/libiqctl.so" ]]; then
        cp $BCM_FSINSTALL_DIR/lib/libiqctl.so ${D}/${base_libdir}
    fi
    mkdir -p ${D}/etc/telephonyProfiles.d
    cp $BCM_FSINSTALL_DIR/etc/telephonyProfiles.d/USA_profile.xml ${D}/etc/telephonyProfiles.d

    if [[ "${BRCM_PKTCBL_ENABLE}" = "y" ]]; then
        cp -r ${S}/targets/fs.src/etc/voice ${D}/etc
    fi

    # The voice mdm cli is for debugging purpose only but is very useful when the HAL or other
    # components are not working as expected.
    cp $BCM_FSINSTALL_DIR/bin/voice_mdmcli ${D}/${base_bindir}

    if [[ -f "$BCM_FSINSTALL_DIR/bin/snmpd" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/snmpd ${D}/${base_bindir}
    fi
}

install_userspace_files () {
    BCM_FSINSTALL_DIR="${S}/targets/${BRCM_SOC_PROFILE}/fs.install"

    # Consumer SDK builds produce a partially populated fs.install.
    # Tolerate missing files to allow the build to complete.
    if [ "${BCASDK_CONSUMER}" = "1" ]; then
        set +e
    fi

    mkdir -p ${D}/${base_libdir}
    mkdir -p ${D}/${base_bindir}
    mkdir -p ${D}/etc/init.d
    mkdir -p ${D}/etc/adsl
    mkdir -p ${D}/etc/modules-load.d
    mkdir -p ${D}/opt/scripts
    mkdir -p ${D}/opt/modules
    mkdir -p ${D}${base_libdir}/systemd/system

    install_rdpa
    install_archer
    install_crossbow

    if [[ "${BUILD_BCM_BSTORM}" = "y" ]]; then
        install_bstorm
    fi
    if [[ "${BCM_OPTEE}" = "y" ]]; then
        install_optee
    fi
    if ${@bb.utils.contains('DISTRO_FEATURES', 'SPDSVC', 'true', 'false', d)}; then
        install_spdt
    fi

    cp $BCM_FSINSTALL_DIR/lib/libbcm_generic_hal.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libethctl.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libethswctl.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libfcctl.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libblogctl.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libbridgeutil.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libtmctl.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libbcmmcast.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libcms_core.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libmdm_db.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libcms_dal.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libcms_qdm.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libbcm_comp_md.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libmdm_cli.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libnanoxml.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libframework_cli.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libbcm_util.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libsys_util.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libgen_util.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libbcm_flashutil.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libbcm_boardctl.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libcms_util.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libcms_msg.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libmaclimit.so ${D}/${base_libdir}
    cp $BCM_FSINSTALL_DIR/lib/libbp3hal.so ${D}/${base_libdir}

    if [[ -e "$BCM_FSINSTALL_DIR/lib/libvlansubif-linux_std.so" ]]; then
        cp $BCM_FSINSTALL_DIR/lib/libvlansubif-linux_std.so ${D}/${base_libdir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/lib/libwanconf.so" ]]; then
        cp $BCM_FSINSTALL_DIR/lib/libwanconf.so ${D}/${base_libdir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/lib/libeponctl.so" ]]; then
        cp $BCM_FSINSTALL_DIR/lib/libeponctl.so ${D}/${base_libdir}
    fi

    cp $BCM_FSINSTALL_DIR/lib/libcutest.so ${D}/${base_libdir}

    cp $BCM_FSINSTALL_DIR/bin/fcctl ${D}/${base_bindir}
    cp -d $BCM_FSINSTALL_DIR/bin/fc ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/blogctl ${D}/${base_bindir}
    cp -d $BCM_FSINSTALL_DIR/bin/blog ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/scratchpadctl ${D}/${base_bindir}
    cp -d $BCM_FSINSTALL_DIR/bin/pspctl ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/ethswctl ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/ethctl ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/bcm_msgd ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/mcpd ${D}/${base_bindir}

    install -d ${D}/webs
    if [[ -e "$BCM_FSINSTALL_DIR/bin/httpd_standalone" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/httpd_standalone ${D}/${base_bindir}
        cp $BCM_FSINSTALL_DIR/bin/wan_link_handler.sh ${D}/${base_bindir}
	cp -r $BCM_FSINSTALL_DIR/webs/* ${D}/webs/
    fi

    cp $BCM_FSINSTALL_DIR/bin/mcpctl ${D}/${base_bindir}
    cp -d $BCM_FSINSTALL_DIR/bin/mcp ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/bcmmcastctl ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/bcm_bootstate ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/tmctl ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/maclimit ${D}/${base_bindir}
    cp -d $BCM_FSINSTALL_DIR/bin/mlmt ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/bcm_flashutil ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/bcm_flasher ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/bp3 ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/dhcpe ${D}/${base_bindir}
    if [[ -e "$BCM_FSINSTALL_DIR/bin/rtpolicy" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/rtpolicy ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/rtpolicy_bg" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/rtpolicy_bg ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/bcmcli" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/bcmcli ${D}/${base_bindir}
    fi
    cp $BCM_FSINSTALL_DIR/bin/bcm_restoredefault ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/bin/mem_report.sh ${D}/${base_bindir}
    if [[ -e "$BCM_FSINSTALL_DIR/bin/bcmnetdevctl" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/bcmnetdevctl ${D}/${base_bindir}
        cp -d $BCM_FSINSTALL_DIR/bin/bcmnetdev ${D}/${base_bindir}
    fi
    cp $BCM_FSINSTALL_DIR/bin/zramcfg ${D}/${base_bindir}
    if [[ -e "$BCM_FSINSTALL_DIR/bin/iptvdiag" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/iptvdiag ${D}/${base_bindir}
    fi

    install_powerctl
    install_e2fsprogs

    if [[ -e "$BCM_FSINSTALL_DIR/opt/modules/openvswitch/openvswitch.ko" ]]; then
        cp -r $BCM_FSINSTALL_DIR/opt/modules/openvswitch ${D}/opt/modules/
    fi

    # This is for VFBIO filesystem which is used by SMC SoC
    if [[ -e "$BCM_FSINSTALL_DIR/bin/vfbio_lvm" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/vfbio_lvm ${D}/${base_bindir}
    fi

    # Install pciectl
    if [[ -e "$BCM_FSINSTALL_DIR/bin/pciectl" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/pciectl ${D}/${base_bindir}
    fi

    cp $BCM_FSINSTALL_DIR/bin/bpmctl ${D}/${base_bindir}
    cp -d $BCM_FSINSTALL_DIR/bin/bpm ${D}/${base_bindir}
    if [[ -e "$BCM_FSINSTALL_DIR/bin/mpmctl" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/mpmctl ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/hmc" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/hmc ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/hwfctl" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/hwfctl ${D}/${base_bindir}
        cp -d $BCM_FSINSTALL_DIR/bin/hwf ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/loopdetect" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/loopdetect ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/qoed" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/qoed ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/qoectl" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/qoectl ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/stress" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/stress ${D}/${base_bindir}
        cp $BCM_FSINSTALL_DIR/opt/scripts/stress-* ${D}/opt/scripts/ 2>/dev/null || true
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/tmsctl" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/tmsctl ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/usbhct" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/usbhct ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/otpctl" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/otpctl ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/bcm_tkcore_collect" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/bcm_tkcore_collect ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/bnl_mon" ]]; then
        cp $BCM_FSINSTALL_DIR/lib/libbcm_bnl.so ${D}/${base_libdir}
        cp $BCM_FSINSTALL_DIR/bin/bnl_mon ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/bin/flash_perf" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/flash_perf ${D}/${base_bindir}
    fi

    cp $BCM_FSINSTALL_DIR/lib/systemd/system/broadcom-drivers.service ${D}/${base_libdir}/systemd/system/
    cp $BCM_FSINSTALL_DIR/lib/systemd/system/broadcom-env-setup.service ${D}/${base_libdir}/systemd/system/
    cp $BCM_FSINSTALL_DIR/lib/systemd/system/broadcom-static-nodes.service ${D}/${base_libdir}/systemd/system/
    cp $BCM_FSINSTALL_DIR/lib/systemd/system/broadcom-mountdata.service ${D}/${base_libdir}/systemd/system/
    cp $BCM_FSINSTALL_DIR/lib/systemd/system/broadcom-savebootlog.service ${D}/${base_libdir}/systemd/system/

    if [[ -e "$BCM_FSINSTALL_DIR/bin/bcm_linkd" ]]; then
        cp $BCM_FSINSTALL_DIR/bin/bcm_linkd ${D}/${base_bindir}
    fi
    if [[ -e "$BCM_FSINSTALL_DIR/lib/systemd/system/broadcom-linkd.service" ]]; then
        cp $BCM_FSINSTALL_DIR/lib/systemd/system/broadcom-linkd.service ${D}/${base_libdir}/systemd/system/
    fi

    cp $BCM_FSINSTALL_DIR/bin/memaccess ${D}/${base_bindir}
    cp -d $BCM_FSINSTALL_DIR/opt/scripts/db ${D}/opt/scripts
    cp -d $BCM_FSINSTALL_DIR/opt/scripts/dh ${D}/opt/scripts
    cp -d $BCM_FSINSTALL_DIR/opt/scripts/dw ${D}/opt/scripts
    cp -d $BCM_FSINSTALL_DIR/opt/scripts/fb ${D}/opt/scripts
    cp -d $BCM_FSINSTALL_DIR/opt/scripts/fh ${D}/opt/scripts
    cp -d $BCM_FSINSTALL_DIR/opt/scripts/fw ${D}/opt/scripts
    cp -d $BCM_FSINSTALL_DIR/opt/scripts/sb ${D}/opt/scripts
    cp -d $BCM_FSINSTALL_DIR/opt/scripts/sh ${D}/opt/scripts
    cp -d $BCM_FSINSTALL_DIR/opt/scripts/sw ${D}/opt/scripts
    cp $BCM_FSINSTALL_DIR/opt/scripts/bcmlog ${D}/opt/scripts
    cp $BCM_FSINSTALL_DIR/opt/scripts/dumpmem ${D}/opt/scripts
    cp $BCM_FSINSTALL_DIR/opt/scripts/setmem ${D}/opt/scripts
    cp $BCM_FSINSTALL_DIR/opt/scripts/dumpsysinfo.sh ${D}/opt/scripts

    cp $BCM_FSINSTALL_DIR/etc/init.d/mount-data.inc ${D}/etc/
    cp $BCM_FSINSTALL_DIR/etc/broadcom_env_setup.sh ${D}/etc
    cp $BCM_FSINSTALL_DIR/etc/broadcom_wan_stop.sh ${D}/etc
    cp $BCM_FSINSTALL_DIR/etc/broadcom_service_env.conf ${D}/etc
    cp $BCM_FSINSTALL_DIR/etc/modules-load.d/broadcom_network.conf ${D}/etc/modules-load.d
    cp $BCM_FSINSTALL_DIR/etc/broadcom_mountdata.sh ${D}/etc
    sed -i 's/^.*mount-data.inc.*$/source \/etc\/mount-data.inc/' ${D}/etc/broadcom_mountdata.sh
    cp -r $BCM_FSINSTALL_DIR/etc/cms_entity_info.d ${D}/etc

    cp ${S}/targets/fs.src/etc/make_static_devnodes.sh ${D}/etc
    cp ${S}/targets/fs.src/etc/init.d/kfencedump.sh ${D}/etc
    cp ${S}/targets/fs.src/etc/init.d/system-config.sh ${D}/etc
    sed -i 's|/etc/init.d/kfencedump.sh|/etc/kfencedump.sh|g' ${D}/etc/system-config.sh
    cp ${S}/targets/fs.src/etc/mdev.conf ${D}/etc
    cp ${S}/targets/fs.src/etc/mdev_eth.sh ${D}/etc
    cp ${S}/targets/fs.src/etc/mdev_storage.sh ${D}/etc
    cp ${S}/targets/fs.src/etc/make_mmc_links.sh ${D}/etc
    cp ${S}/targets/fs.src/etc/mdev_tkcore_block.sh ${D}/etc
    cp ${S}/targets/fs.src/etc/get_rootfs_dev.sh ${D}/etc

    cp $BCM_FSINSTALL_DIR/etc/init.d/wdtd.sh ${D}/etc/
    cp $BCM_FSINSTALL_DIR/bin/wdtctl ${D}/${base_bindir}
    cp $BCM_FSINSTALL_DIR/lib/systemd/system/broadcom-wdt.service ${D}/${base_libdir}/systemd/system/

    # Install serdes_vi and its jobs and scripts, for 68880, 6837, 68375 and 6813 which has enabled BUILD_SERDES_VI
    if [[ "${BUILD_SERDES_VI}" = "y" ]]; then
        cp $BCM_FSINSTALL_DIR/etc/init.d/serdes_vi.sh ${D}/etc/
        cp $BCM_FSINSTALL_DIR/bin/serdes_vi ${D}/${base_bindir}
        cp -rf $BCM_FSINSTALL_DIR/etc/vi_jobs ${D}/etc/
        cp -rf $BCM_FSINSTALL_DIR/etc/vi_scripts ${D}/etc/
        cp $BCM_FSINSTALL_DIR/lib/systemd/system/broadcom-serdes_vi.service ${D}/${base_libdir}/systemd/system/
        cp $BCM_FSINSTALL_DIR/lib/libeyescope.so ${D}/${base_libdir}
	cp $BCM_FSINSTALL_DIR/bin/eyescope ${D}/${base_bindir}
    fi

    if [[ "${BRCM_DRIVER_TC}" = "y" ]]; then
        cp $BCM_FSINSTALL_DIR/etc/init.d/tc-config ${D}/etc/
        cp ${S}/targets/fs.src/etc/mdev_tc.sh ${D}/etc/
    fi

    if [[ -e "$BCM_FSINSTALL_DIR/lib/libbcm_score.so" ]]; then
        cp $BCM_FSINSTALL_DIR/lib/libbcm_score.so ${D}/${base_libdir}
        cp $BCM_FSINSTALL_DIR/bin/score_mon ${D}/${base_bindir}
    fi

    if [[ "${BUILD_DPI}" = "y" ]]; then
        install_dpi
    fi

    if [[ "${BRCM_VOICE_ENABLE}" = "y" ]]; then
        install_voice
    fi

    cp ${S}/targets/fs.src/etc/init.d/bcm-base-drivers.head ${D}/etc/init.d
    cp ${S}/targets/fs.src/etc/init.d/bcm-base-drivers.list ${D}/etc/init.d
    cp ${S}/targets/fs.src/etc/init.d/bcm-base-drivers.tail ${D}/etc/init.d
    cp ${S}/targets/fs.src/etc/init.d/bcm-late-drivers.head ${D}/etc/init.d
    cp ${S}/targets/fs.src/etc/init.d/bcm-late-drivers.list ${D}/etc/init.d
    cp ${S}/targets/fs.src/etc/init.d/bcm-late-drivers.tail ${D}/etc/init.d

    if [ "${BCASDK_CONSUMER}" = "1" ]; then
        set -e
    fi
}
