inherit systemd
inherit wifi_util
inherit brcm_utilities
FILESEXTRAPATHS_prepend := "${THISDIR}/${PN}:"
PROVIDES += "iw"
RPROVIDES_${PN} += "iw"
RCONFLICTS_${PN} += "iw"
RREPLACES_${PN} += "iw"

INHIBIT_PACKAGE_STRIP = "${@bb.utils.contains('WIFI_AGENT_DEBUG', 'y', "1", "",d)}"
INHIBIT_PACKAGE_DEBUG_SPLIT = "${@bb.utils.contains('WIFI_AGENT_DEBUG', 'y', "1", "",d)}"

DEPENDS += " libxml2 libpcre2 "

WLIMPL_DIR := "${@os.path.basename(d.getVar('WLIMPL_PATH'))}"

SRC_URI += "file://userspace/private/apps/wlan;subdir=source"
SRC_URI += "file://userspace/private/apps/nvram;subdir=source"
SRC_URI += "file://userspace/private/apps/hndrouter;subdir=source"
SRC_URI += "file://userspace/private/libs/wlcsm;subdir=source"
SRC_URI += "file://bcmdrivers/opensource/char/bcm_knvram/impl1/;subdir=source"
SRC_URI += "file://bcmdrivers/broadcom/net/wl/${WLIMPL_DIR}/;subdir=source"

python () {
    import re
    rdk_branch = d.getVar('CMF_GIT_BRANCH')
    if re.match(r'.*rdkb.*-kirkstone.*',rdk_branch):
        d.appendVar('DEPENDS', ' autoconf-native automake-native ')
}

TARGET_FS_INSTALL_ROOT="${S}/targets/${BRCM_SOC_PROFILE}/fs.install"

SYSTEMD_SERVICE:${PN} += " broadcom-wifi-hndmfg.service "
SYSTEMD_SERVICE:${PN} += " broadcom-wifi-hndnvram.service "
SYSTEMD_SERVICE:${PN} += " broadcom-wifi-drivers.service "
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

do_install_append() {

    ROOT_BIN=${TARGET_FS_INSTALL_ROOT}/bin
    brcm_install ${ROOT_BIN}/dhdctl ${D}/${base_bindir}/dhdctl
    brcm_install ${ROOT_BIN}/ceventd ${D}/${base_bindir}/ceventd
    brcm_install ${ROOT_BIN}/hapd_conf ${D}/${base_bindir}/hapd_conf
    brcm_install ${ROOT_BIN}/nvram ${D}/${base_bindir}/nvram
    brcm_install ${ROOT_BIN}/wifi_api ${D}/${base_bindir}/wifi_api
    brcm_install ${ROOT_BIN}/wifi_rdk_initd ${D}/${base_bindir}/wifi_rdk_initd
    brcm_install ${ROOT_BIN}/wifihal_test ${D}/${base_bindir}/wifihal_test
    brcm_install ${ROOT_BIN}/wlaffinity ${D}/${base_bindir}/wlaffinity
    brcm_install ${ROOT_BIN}/wldsps ${D}/${base_bindir}/wldsps
    brcm_install ${ROOT_BIN}/wlctl ${D}/${base_bindir}/wlctl
    brcm_install ${ROOT_BIN}/wlssk ${D}/${base_bindir}/wlssk
    brcm_install ${ROOT_BIN} ${D}/${base_bindir} 'w*.sh'
    brcm_install ${ROOT_BIN}/eapd ${D}/${base_bindir}/eapd

    ROOT_INITD=${TARGET_FS_INSTALL_ROOT}/etc/init.d
    brcm_install ${ROOT_INITD}/bcm-wlan-drivers.sh ${D}/bcm_userspace/init.d/bcm-wlan-drivers.sh
    brcm_install ${ROOT_INITD}/hndmfg.sh ${D}/bcm_userspace/init.d/hndmfg.sh
    brcm_install ${ROOT_INITD}/hndnvram.sh ${D}/bcm_userspace/init.d/hndnvram.sh
    brcm_install ${ROOT_INITD}/mdev_wl.sh ${D}/bcm_userspace/init.d/mdev_wl.sh

    brcm_install ${ROOT_INITD}/wifi.sh ${D}/bcm_userspace/init.d/wifi.sh

    ROOT_SBIN=${TARGET_FS_INSTALL_ROOT}/sbin
    brcm_install ${ROOT_SBIN}/bcm_dwds_hot_plug.sh ${D}/bcm_userspace/init.d/bcm_dwds_hot_plug.sh
    brcm_install ${ROOT_SBIN}/wps_pbcd ${D}/${base_bindir}/wps_pbcd
    brcm_install ${ROOT_SBIN}/rc ${D}/${base_bindir}/rc
    brcm_install ${ROOT_SBIN}/wifi_setup ${D}/${base_bindir}/wifi_setup
    brcm_install ${ROOT_SBIN}/erase ${D}/${base_bindir}/erase
    brcm_install ${ROOT_SBIN} ${D}/${base_bindir}  '*.sh'
    brcm_install ${TARGET_FS_INSTALL_ROOT}/etc/wlan ${D}/etc/wlan

    ROOT_LIB=${TARGET_FS_INSTALL_ROOT}/lib
    brcm_install ${ROOT_LIB}/libmdm2_wifi.so ${D}/${base_libdir}/libmdm2_wifi.so
    brcm_install ${ROOT_LIB}/libmdm_cbk_wifi.so ${D}/${base_libdir}/libmdm_cbk_wifi.so
    brcm_install ${ROOT_LIB}/libnv2hapdcfg.so ${D}/${base_libdir}/libnv2hapdcfg.so
    brcm_install ${ROOT_LIB}/libnvram.so ${D}/${base_libdir}/libnvram.so
    brcm_install ${ROOT_LIB}/libssk_util.so ${D}/${base_libdir}/libssk_util.so
    brcm_install ${ROOT_LIB}/libstaged.so ${D}/${base_libdir}/libstaged.so
    brcm_install ${ROOT_LIB}/libwlcsm.so ${D}/${base_libdir}/libwlcsm.so
    brcm_install ${ROOT_LIB}/libwldpd.so ${D}/${base_libdir}/libwldpd.so
    brcm_install ${ROOT_LIB}/libwldm.so ${D}/${base_libdir}/libwldm.so
    brcm_install ${ROOT_LIB}/libwlmdm.so ${D}/${base_libdir}/libwlmdm.so
    brcm_install ${ROOT_LIB}/libwbddataelms.so ${D}/${base_libdir}/libwbddataelms.so
    brcm_install ${ROOT_LIB}/libpmd.so ${D}/${base_libdir}/libpmd.so
    brcm_install ${ROOT_LIB}/libwlsysutil.so ${D}/${base_libdir}/libwlsysutil.so
    install -m 0644 ${ROOT_LIB}/systemd/system/broadcom-wifi-drivers.service ${D}${systemd_system_unitdir}
    install -m 0644 ${ROOT_LIB}/systemd/system/broadcom-wifi-hndmfg.service ${D}${systemd_system_unitdir}
    install -m 0644 ${ROOT_LIB}/systemd/system/broadcom-wifi-hndnvram.service ${D}${systemd_system_unitdir}

    ROOT_ULIB=${TARGET_FS_INSTALL_ROOT}/usr/lib
    brcm_install ${ROOT_ULIB}/libbcm.so ${D}/${libdir}/libbcm.so
    brcm_install ${ROOT_ULIB}/libbcmcrypto.so ${D}/${libdir}/libbcmcrypto.so
    brcm_install ${ROOT_ULIB}/libbshared.so ${D}/${libdir}/libbshared.so
    brcm_install ${ROOT_ULIB}/libceshared.so ${D}/${libdir}/libceshared.so
    brcm_install ${ROOT_ULIB}/libi5api.so ${D}/${libdir}/libi5api.so
    brcm_install ${ROOT_ULIB}/libieee1905.so ${D}/${libdir}/libieee1905.so
    brcm_install ${ROOT_ULIB}/libshared.so ${D}/${libdir}/libshared.so
    brcm_install ${ROOT_ULIB}/libwbdshared.so ${D}/${libdir}/libwbdshared.so
    brcm_install ${ROOT_ULIB}/libwpa_client.so ${D}/${libdir}/libwpa_client.so

    ROOT_USBIN=${TARGET_FS_INSTALL_ROOT}/usr/sbin
    brcm_install ${ROOT_USBIN}/WlGetDriverCfg.sh ${D}/${sbindir}/WlGetDriverCfg.sh
    brcm_install ${ROOT_USBIN}/WlGetDriverStats.sh ${D}/${sbindir}/WlGetDriverStats.sh
    brcm_install ${ROOT_USBIN}/acs_cli2 ${D}/${sbindir}/acs_cli2
    brcm_install ${ROOT_USBIN}/acsd2 ${D}/${sbindir}/acsd2
    brcm_install ${ROOT_USBIN}/appeventd ${D}/${sbindir}/appeventd
    brcm_install ${ROOT_USBIN}/aspmd ${D}/${sbindir}/aspmd
    brcm_install ${ROOT_USBIN}/bsd ${D}/${sbindir}/bsd
    brcm_install ${ROOT_USBIN}/debug_monitor ${D}/${sbindir}/debug_monitor
    brcm_install ${ROOT_USBIN}/dhd ${D}/${sbindir}/dhd
    brcm_install ${ROOT_USBIN}/ecbd ${D}/${sbindir}/ecbd
    brcm_install ${ROOT_USBIN}/emf ${D}/${sbindir}/emf
    brcm_install ${ROOT_USBIN}/envram ${D}/${sbindir}/envram
    brcm_install ${ROOT_USBIN}/envrams ${D}/${sbindir}/envrams
    brcm_install ${ROOT_USBIN}/epi_ttcp ${D}/${sbindir}/epi_ttcp
    brcm_install ${ROOT_USBIN}/eventd ${D}/${sbindir}/eventd
    brcm_install ${ROOT_USBIN}/hnddm.sh ${D}/${sbindir}/hnddm.sh
    brcm_install ${ROOT_USBIN}/hostapd ${D}/${sbindir}/hostapd
    brcm_install ${ROOT_USBIN}/hostapd_cli ${D}/${sbindir}/hostapd_cli
    brcm_install ${ROOT_USBIN}/i5ctl ${D}/${sbindir}/i5ctl
    brcm_install ${ROOT_USBIN}/ieee1905 ${D}/${sbindir}/ieee1905
    brcm_install ${ROOT_USBIN}/igs ${D}/${sbindir}/igs
    brcm_install ${ROOT_USBIN}/ssd ${D}/${sbindir}/ssd
    brcm_install ${ROOT_USBIN}/toad ${D}/${sbindir}/toad
    brcm_install ${ROOT_USBIN}/wb_cli ${D}/${sbindir}/wb_cli
    brcm_install ${ROOT_USBIN}/wbd_master ${D}/${sbindir}/wbd_master
    brcm_install ${ROOT_USBIN}/wbd_slave ${D}/${sbindir}/wbd_slave
    brcm_install ${ROOT_USBIN}/wl ${D}/${sbindir}/wl
    brcm_install ${ROOT_USBIN}/wl_server_socket ${D}/${sbindir}/wl_server_socket
    brcm_install ${ROOT_USBIN}/wlconf ${D}/${sbindir}/wlconf
    brcm_install ${ROOT_USBIN}/wifi_dsps.sh  ${D}/usr/sbin
    brcm_install ${ROOT_USBIN}/wpa_cli ${D}/${sbindir}/wpa_cli
    brcm_install ${ROOT_USBIN}/wpa_supplicant ${D}/${sbindir}/wpa_supplicant
    brcm_install ${ROOT_USBIN}/iw  ${D}/usr/sbin

    # Consumer SDK (BCASDK_CONSUMER): Wi-Fi profiles often leave BUILD_BRCM_HOSTAPD unset, so the
    # SDK never stages iw under targets/${BRCM_SOC_PROFILE}/fs.install/usr/sbin/. brcm_install then
    # skips silently. The bcm-consumer tarball can still ship a prebuilt iw next to the opensource
    # router_tools sources (built when the tarball was produced from a full SDK). Copy that binary
    # so /usr/sbin/iw exists and RPROVIDES_iw on this package remains valid for brcm_checkwifi.sh
    # and similar scripts. Full-source builds already get iw from fs.install above.
    IW_SHIPPED="${S}/bcmdrivers/broadcom/net/wl/${WLIMPL_DIR}/main/components/opensource/router_tools/iw/iw"
    if [ "${BCASDK_CONSUMER}" = "1" ] && [ ! -f "${D}/usr/sbin/iw" ] && [ -f "${IW_SHIPPED}" ]; then
        install -d "${D}/usr/sbin"
        install -m 0755 "${IW_SHIPPED}" "${D}/usr/sbin/iw"
    fi

    # Consumer SDK: install WiFi runtime artifacts (config, scripts) from the consumer staging dir.
    # WIFI_CONSUMER_DIR = ${BCASDK_ROOT}/userspace/private/apps/wlan/rdk/consumer, populated by
    # create-consumer (bcm-consumer do_configure:append injects from bcm-userspace's do_deploy).
    if [ "${BCASDK_CONSUMER}" = "1" ]; then
        brcm_install "${WIFI_CONSUMER_DIR}/etc/wlan" "${D}/etc/wlan" '*.txt'
        brcm_install "${WIFI_CONSUMER_DIR}/etc/wlan/antgdata" "${D}/etc/wlan/antgdata"
        brcm_install "${WIFI_CONSUMER_DIR}/bin" "${D}${base_bindir}"
        brcm_install "${WIFI_CONSUMER_DIR}/bin" "${D}${base_bindir}" \
            "wifi_setup_${TARGET_ARCH}.shipped" "wifi_setup"
    fi

    brcm_install ${TARGET_FS_INSTALL_ROOT}/usr/bin/taskset ${D}/${sbindir}/taskset
    
    #wifi_dsps.sh for enahnced deep power down
    mkdir -p ${D}/usr/local/etc
    ln -sf /etc/wlan ${D}/usr/local/etc/wlan


    # Fix file conflict with libcares-dev package during SDK population
    # The bcm-userspace-dev package should not install c-ares headers
    # as they are already provided by libcares-dev
    # This only affects the -dev package used in SDK, not the runtime package
    # Remove c-ares header files that conflict with libcares-dev
    # These files go into bcm-userspace-dev (via FILES_${PN}-dev = "${includedir}/")
    # and conflict with libcares-dev during SDK population

    rm -f ${D}/usr/include/ares.h
    rm -f ${D}/usr/include/ares_build.h
    rm -f ${D}/usr/include/ares_dns.h
    rm -f ${D}/usr/include/ares_nameser.h
    rm -f ${D}/usr/include/ares_version.h
    rm -f ${D}/usr/include/ares_rules.h
}

# remove wl_mlo_config nvram default from default_onewifi.txt when wlmlo enabled
do_install:append:wlmlo () {
    sed -i '/^wl_mlo_config.*/d' ${D}/etc/wlan/nvram_default_onewifi.txt 2>/dev/null || true
}

# OneWiFi (OVERRIDES contains onewifi): set default SSID values (only after =) in AP nvram defaults
do_install:append:onewifi () {
    if [ -f ${D}/etc/wlan/nvram_default_ap.txt ]; then
        sed -i \
            -e 's/^wl0\.1_ssid=.*/wl0.1_ssid=BROADCOM-WLMLO/' \
            -e 's/^wl1\.1_ssid=.*/wl1.1_ssid=BROADCOM-WLMLO/' \
            -e 's/^wl2\.1_ssid=.*/wl2.1_ssid=BROADCOM-WLMLO/' \
            ${D}/etc/wlan/nvram_default_ap.txt
    fi
}

# Ensure bcm-userspace-dev depends on libcares-dev since we're removing the headers
#RDEPENDS_${PN}-dev += "libcares-dev"

# Consumer SDK PRODUCE side: deploy WiFi runtime artifacts so bcm-consumer can inject them into
# the tarball staging tree (${S}/userspace/private/apps/wlan/rdk/consumer/).  Fires only in
# create-consumer (BCASDK_CONSUMER unset); guarded so it is a no-op in build-consumer and plain builds.
do_deploy() {
    [ -n "${BCASDK_CONSUMER}" ] && return 0

    install -d "${DEPLOY_DIR}/wifi-consumer/etc/wlan"
    install -d "${DEPLOY_DIR}/wifi-consumer/bin"
    [ -d "${D}/etc/wlan" ] && \
        cp -rf "${D}/etc/wlan/." "${DEPLOY_DIR}/wifi-consumer/etc/wlan/" 2>/dev/null || true
    for script in "${D}${base_bindir}/"*.sh; do
        [ -f "${script}" ] && install -m 0755 "${script}" "${DEPLOY_DIR}/wifi-consumer/bin/"
    done
    [ -f "${D}${base_bindir}/wifi_setup" ] && \
        install -m 0755 "${D}${base_bindir}/wifi_setup" "${DEPLOY_DIR}/wifi-consumer/bin/"
    for name in ${CONSUMER_FILES}; do
        rel_dir=$(brcm_find_file "${D}" "${name}")
        if [ -n "${rel_dir}" ]; then
            install -d "${DEPLOY_DIR}/wifi-consumer/${rel_dir}"
            install -m 0755 "${D}/${rel_dir}/${name}" "${DEPLOY_DIR}/wifi-consumer/${rel_dir}/${name}_${TARGET_ARCH}.shipped"
        fi
    done
    bbplain "Consumer SDK: WiFi artifacts staged to ${DEPLOY_DIR}/wifi-consumer"
}
addtask deploy after do_install before do_build
