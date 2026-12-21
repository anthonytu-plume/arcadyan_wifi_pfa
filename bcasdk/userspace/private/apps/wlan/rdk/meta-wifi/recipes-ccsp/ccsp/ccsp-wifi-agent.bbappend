
require ccsp_common_util.inc

#require ccsp_common_rpi.inc

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

INHIBIT_PACKAGE_STRIP = "${@bb.utils.contains('WIFI_AGENT_DEBUG', 'y', "1", "",d)}"
INHIBIT_PACKAGE_DEBUG_SPLIT = "${@bb.utils.contains('WIFI_AGENT_DEBUG', 'y', "1", "",d)}"

DEPENDS_append = " json-c"


CFLAGS_append += " -U_COSA_SIM_ -fno-exceptions -ffunction-sections -fdata-sections -fomit-frame-pointer -fno-strict-aliasing \
           -D_DSLH_STUN_ -D_NO_PKI_KB5_SUPPORT -D_BBHM_SSE_FILE_IO -D_ANSC_USE_OPENSSL_ \
           -D_COSA_INTEL_USG_ARM_ -D_COSA_FOR_COMCAST_ -D_NO_EXECINFO_H_\
           -DBUILD_WEB -D_NO_ANSC_ZLIB_ -D_DEBUG -U_ANSC_IPV6_COMPATIBLE_ -D_COSA_BCM_ARM_ -DUSE_NOTIFY_COMPONENT \
           -DENABLE_SD_NOTIFY -UPARODUS_ENABLE -U_PLATFORM_RASPBERRYPI_ \
           -DWPA3_PERSONAL_TRANSITION_AKM24_SUPPORTED \
           -D_ENABLE_BAND_STEERING_ -DBRCM_RDKB -DRDK_BUILD -DBCA_CPEROUTER_RDK"


CFLAGS_append += "-Wno-unused-variable -Wno-unused-parameter -Wno-format -Wno-sign-compare"
CFLAGS_append += " -DWIFI_HAL_VERSION_3 -Wno-unused-but-set-variable -Wno-maybe-uninitialized"
CFLAGS_append += " -D_2_5G_ETHERNET_SUPPORT_"
CFLAGS_append += " -DCONFIG_DFS"

LDFLAGS += " \
	-lutopiautil \
	-lprivilege \
	-ljson-c \
	   "

SRC_URI_append = " \
    file://bridge_mode.sh \
"

do_install_append(){
     install -m 777 ${D}/usr/bin/CcspWifiSsp -t ${D}/usr/ccsp/wifi/
     #ln -sf  /data/CcspWifiSsp ${D}/usr/ccsp/wifi/CcspWifiSsp
     #install -m 755 ${S}/scripts/cosa_start_wifiagent.sh ${D}/usr/ccsp/wifi
     install -m 777 ${WORKDIR}/bridge_mode.sh ${D}/usr/ccsp/wifi/
     install -d ${D}${systemd_unitdir}/system/ccspwifiagent.service.d/
     install -m 777 ${WORKDIR}/wifi-agent.conf ${D}${systemd_unitdir}/system/ccspwifiagent.service.d/wifi-agent.conf
}

FILES_${PN} += " \
    ${prefix}/ccsp/wifi/CcspWifiSsp \
    ${prefix}/ccsp/wifi/bridge_mode.sh \
    ${systemd_unitdir}/system/ccspwifiagent.service.d/wifi-agent.conf \
"

python() {
    rel_year = brcm_rdk_release_year(d)

    diftag=f"{'2026q2-' if rel_year == 2026 else ''}"

    pn_name = d.getVar('PN') 
    d.appendVar(f"FILES_{pn_name}",' /lib/systemd/system/ccspwifiagent.service.d')
    d.appendVar(f"FILES_{pn_name}",' /usr/bin/wifi_events_consumer')


    d.appendVar('SRC_URI', ' file://SWRDKB-465_wifi_restartHostApd.patch')
    d.appendVar('SRC_URI', ' file://SWRDKB-497_apshealth.patch')
    d.appendVar('SRC_URI', ' file://SWRDKB-1037_ccsp_wifi_agent.patch')
    d.appendVar('SRC_URI',f" file://0001-{diftag}fix-halv3.patch")
    d.appendVar('SRC_URI', ' file://0002-fix-mgmt_frame_received_callback-not-defined.patch')
    d.appendVar('SRC_URI', ' file://0003-json-c-conflict.patch')
    d.appendVar('SRC_URI', ' file://0004-add-encr_aes_gcmp256.patch')
    d.appendVar('SRC_URI',f" file://0005-{diftag}thirdRadio-320M-fix.patch")
    d.appendVar('SRC_URI', ' file://0006-add-add-sae-ext-support.patch')
    d.appendVar('SRC_URI', ' file://0007-mlo-dmcli-apply-fix.patch')

}

SRC_URI_append += " file://wifi-agent.conf "
