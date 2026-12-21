# Consumer SDK: wanconf service is preserved
SYSTEMD_SERVICE:${PN}:append = "           \
    broadcom-wanconf.service        \
"
do_install:append () {
      # Consumer SDK: GPON libraries and binaries may be absent from fs.install
      if [ "${BCASDK_CONSUMER}" = "1" ]; then
          set +e
      fi

      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libbcm_generic_gpon_hal.so ${D}/${base_libdir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libomci_pm.so ${D}/${base_libdir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libomci_pal.so ${D}/${base_libdir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libomci_core.so ${D}/${base_libdir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libomcipm_drv.so ${D}/${base_libdir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libomciutil.so ${D}/${base_libdir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libgponctl.so ${D}/${base_libdir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libomci_sal.so ${D}/${base_libdir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libmdm_cbk_gpon.so ${D}/${base_libdir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libmdm2_gpon.so ${D}/${base_libdir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libbcmipc.so ${D}/${base_libdir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libmdm_cli_gpon.so ${D}/${base_libdir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libcgi_gpon.so ${D}/${base_libdir}

      if [[ -e "${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libpmd.so" ]]; then
          cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/libpmd.so ${D}/${base_libdir}
      fi
      if [[ -e "${S}/targets/${BRCM_SOC_PROFILE}/fs.install/etc/pmd_fw_img.bin" ]]; then
          cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/etc/pmd_fw_img.bin ${D}/etc/
      fi

      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/gpon_mdmcli ${D}/${base_bindir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/omcicli ${D}/${base_bindir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/wanconf ${D}/${base_bindir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/gponctl ${D}/${base_bindir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/gpond ${D}/${base_bindir}
      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/bin/omcid ${D}/${base_bindir}

      cp ${S}/targets/${BRCM_SOC_PROFILE}/fs.install/lib/systemd/system/broadcom-wanconf.service ${D}/${base_libdir}/systemd/system

      if [ "${BCASDK_CONSUMER}" = "1" ]; then
          set -e
      fi
}
