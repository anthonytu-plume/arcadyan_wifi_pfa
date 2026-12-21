require ccsp_common_onewifi.inc
FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

INHIBIT_PACKAGE_STRIP = "${@bb.utils.contains('WIFI_AGENT_DEBUG', 'y', "1", "",d)}"
INHIBIT_PACKAGE_DEBUG_SPLIT = "${@bb.utils.contains('WIFI_AGENT_DEBUG', 'y', "1", "",d)}"

SRC_URI:remove:ver-2026q2 = "git://github.com/rdk-gdcs/lan_web.git;protocol=https;branch=main_branch_multiap_update;name=lan_web;destsuffix=lan_web"
CFLAGS:remove:ver-2026q2 = " -DONEWIFI_MULTIAP_APP_SUPPORT"
EXTRA_OECONF:remove:ver-2026q2 = " ONEWIFI_MULTIAP_APP_SUPPORT=true"

DEPENDS_append = " mesh-agent rdk-wifi-hal " 
CFLAGS_append = " -DWIFI_HAL_VERSION_3 -Wno-unused-function -D_PLATFORM_BROADCOM_"
CFLAGS_append = " -D_XB7_PRODUCT_REQ_"
CFLAGS_append = " -D_XB8_PRODUCT_REQ_"
CFLAGS_append = " -D_XB6_PRODUCT_REQ_"
LDFLAGS_append = " -ldl"
CFLAGS_remove_dunfell = " -Wno-mismatched-dealloc -Wno-enum-conversion "
CFLAGS_append_aarch64 = " -Wno-error "

do_install:append() {
    install -d ${D}${sysconfdir}/wlan
    install -d ${D}${libdir}/tmpfiles.d
    install -m 0644 ${WORKDIR}/InterfaceMap.json ${D}${sysconfdir}/wlan/InterfaceMap.json
    install -m 0644 ${WORKDIR}/brcm_wl_maplink.conf ${D}${libdir}/tmpfiles.d/brcm_wl_maplink.conf
}

FILES:${PN} += "/usr/bin/wifi_events_consumer"
FILES:${PN} += "${sysconfdir}/wlan/InterfaceMap.json"
FILES:${PN} += "${libdir}/tmpfiles.d/brcm_wl_maplink.conf"

SRC_URI:append := " file://InterfaceMap.json"
SRC_URI:append := " file://brcm_wl_maplink.conf"

SRC_URI:append := " file://0001-dash-c-nodaemon-fix.patch"

do_compile:prepend:ver-2026q2() {
    mkdir -p ${S}/../lan_web/
    touch ${S}/../lan_web/multiap_stub_removed
}

python() {

    rel_year = brcm_rdk_release_year(d)
    rel_q = brcm_rdk_release_quarter(d)

    if (rel_year == 2026 and rel_q == 2):
        d.appendVar('SRC_URI',' file://0002-2026q2-enable-2G-mlo-for-brcm.patch')
        d.appendVar('SRC_URI',' file://0003-2026q2-seed-mld-config-from-nvram.patch')
        d.appendVar('SRC_URI',' file://0004-2026q2-enable-2g-be-on-db-upgrade.patch')
        d.appendVar('SRC_URI',' file://0005-2026q2-fix-mld-link-id-sparse-vap-index.patch')
        d.appendVar('SRC_URI',' file://0006-2026q2-reject-illegal-mlo-map-set.patch')
        d.appendVar('SRC_URI',' file://0007-2026q2-update-webconfig-dml-radios-mld-seed.patch')
    else:
        d.appendVar('SRC_URI',' file://0002-enable-2G-mlo-for-brcm.patch')
}
