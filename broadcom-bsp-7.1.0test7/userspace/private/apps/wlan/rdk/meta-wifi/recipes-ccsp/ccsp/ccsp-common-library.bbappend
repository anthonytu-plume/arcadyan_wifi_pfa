FILESEXTRAPATHS_prepend := "${THISDIR}/${PN}:"

INHIBIT_PACKAGE_STRIP = "${@bb.utils.contains('WIFI_AGENT_DEBUG', 'y', "1", "",d)}"
INHIBIT_PACKAGE_DEBUG_SPLIT = "${@bb.utils.contains('WIFI_AGENT_DEBUG', 'y', "1", "",d)}"

SRC_URI_append = " \
    file://checkbrcmwifisupport.service \
    file://brcmwifiinitialized.path \
    file://stop_agent.sh \
    file://rm_debug_monitor_service_apps.conf \
    file://checkbrcmwifisupport.path \
    file://0001-have-ccspwifiagent-start-by-wifi-ready-path.patch \
    file://brcm_checkwifi.sh \
"

SYSTEMD_SERVICE_${PN}_remove = "checkrpiwifisupport.service"
SYSTEMD_SERVICE_${PN}_remove = "rpiwifiinitialized.path"
SYSTEMD_SERVICE_${PN}_remove = "checkrpiwifisupport.path"

SYSTEMD_SERVICE_${PN} += "checkbrcmwifisupport.service"
SYSTEMD_SERVICE_${PN} += "brcmwifiinitialized.path"
SYSTEMD_SERVICE_${PN} += "checkbrcmwifisupport.path"
SYSTEMD_SERVICE_${PN} += "${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', 'onewifi.service ', 'ccspwifiagent.service', d)}"


do_install_append_class-target () {
    rm -rf ${D}${systemd_unitdir}/system/checkbrcmwifisupport.service
    rm -rf ${D}${systemd_unitdir}/system/brcmwifiinitialized.path
    rm -rf ${D}${systemd_unitdir}/system/checkbrcmwifisupport.path
    mkdir -p ${D}/usr/ccsp/wifi
    install -m 777 ${WORKDIR}/stop_agent.sh ${D}/usr/ccsp/wifi/
    install -D -m 0644 ${WORKDIR}/checkbrcmwifisupport.service ${D}${systemd_unitdir}/system/checkbrcmwifisupport.service
    install -D -m 0644 ${WORKDIR}/brcmwifiinitialized.path ${D}${systemd_unitdir}/system/brcmwifiinitialized.path
    install -D -m 0644 ${WORKDIR}/checkbrcmwifisupport.path ${D}${systemd_unitdir}/system/checkbrcmwifisupport.path
    install -m 777 ${WORKDIR}/brcm_checkwifi.sh ${D}/usr/ccsp/wifi/
    DISTRO_OneWiFi_ENABLED="${@bb.utils.contains('DISTRO_FEATURES','OneWifi','true','false',d)}"
    if [[ $DISTRO_OneWiFi_ENABLED == 'true' ]]; then
        echo "one wifi enabled"
        install -D -m 0644 ${S}/systemd_units/onewifi.service ${D}${systemd_unitdir}/system/onewifi.service
        sed -i "s/Unit=ccspwifiagent.service/Unit=onewifi.service/g"  ${D}${systemd_unitdir}/system/brcmwifiinitialized.path
    else
        sed -i '/^After=.*/s/$/ checkbrcmwifisupport.service/' ${D}${systemd_unitdir}/system/ccspwifiagent.service
    	install -d ${D}${systemd_unitdir}/system/ccspwifiagent.service.d
    	install -m 777 ${WORKDIR}/rm_debug_monitor_service_apps.conf ${D}${systemd_unitdir}/system/ccspwifiagent.service.d/
    fi
    install -d ${D}${systemd_unitdir}/system/checkbrcmwifisupport.service.d
    install -m 777 ${WORKDIR}/rm_debug_monitor_service_apps.conf ${D}${systemd_unitdir}/system/checkbrcmwifisupport.service.d/
    install -d ${D}${systemd_unitdir}/system/broadcom-wifi-drivers.service.d
    install -m 777 ${WORKDIR}/rm_debug_monitor_service_apps.conf ${D}${systemd_unitdir}/system/broadcom-wifi-drivers.service.d/
}

FILES_${PN} += " \
    ${prefix}/ccsp/wifi/stop_agent.sh \
    ${prefix}/ccsp/wifi/brcm_checkwifi.sh \
    ${systemd_unitdir}/system/checkbrcmwifisupport.service.d/rm_debug_monitor_service_apps.conf \
    ${systemd_unitdir}/system/broadcom-wifi-drivers.service.d/rm_debug_monitor_service_apps.conf \
"
# Only include ccspwifiagent.service.d/rm_debug_monitor_service_apps.conf when OneWiFi is NOT enabled
FILES_${PN} += "${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', '', ' ${systemd_unitdir}/system/ccspwifiagent.service.d/rm_debug_monitor_service_apps.conf', d)}"

