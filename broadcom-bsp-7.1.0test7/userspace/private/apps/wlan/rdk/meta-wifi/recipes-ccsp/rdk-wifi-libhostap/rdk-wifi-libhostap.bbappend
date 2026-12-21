require ccsp_common_util.inc
FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

INHIBIT_PACKAGE_STRIP = "${@bb.utils.contains('WIFI_AGENT_DEBUG', 'y', "1", "",d)}"
INHIBIT_PACKAGE_DEBUG_SPLIT = "${@bb.utils.contains('WIFI_AGENT_DEBUG', 'y', "1", "",d)}"

EXTRA_OEMAKE:append= " 'CONFIG_DRIVER_BRCM=y' "
CFLAGS:append= " -DCONFIG_DRIVER_BRCM -DCONFIG_DRIVER_BRCM_MAP "

python() {
    rel_year = brcm_rdk_release_year(d)
    rel_q = brcm_rdk_release_quarter(d)
    distro_features = (d.getVar('DISTRO_FEATURES') or '').split()
    
    if 'OneWifi' in distro_features:
        if (rel_year == 2026 and rel_q == 2):
            d.appendVar('SRC_URI',' file://2026q2-add-missing-defines.patch')
        else:
            d.appendVar('SRC_URI',' file://hostapd_assocresp_PerSta_fix_2.patch')
            d.appendVar('SRC_URI',' file://MLO_Correct_PerStaProfile_rx_link_id_new.patch')
}
