require ccsp_common_brcm.inc
FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

DEPENDS:append = " breakpad"
DEPENDS:append:dunfell = " ${@bb.utils.contains('DISTRO_FEATURES', 'safec', ' safec', ' ', d)}"

CXXFLAGS:append = " \
    -I${STAGING_INCDIR}/breakpad \
    -std=c++11 \
"

SRC_URI:append = " \
    file://ccsp_vendor.h \
    file://utopia.service \
    file://JsonHalServerVoice.service \
    file://RdkTelcoVoiceManager.path \
    file://broadcom-tc-config.service \
"

do_install:append:class-target () {
    # Install "vendor information"
    install -m 0644 ${WORKDIR}/ccsp_vendor.h ${D}${includedir}/ccsp

    # Note the following are from RPI
    # TODO: to check if they are really needed one-by-one
    # Config files and scripts
    install -m 0755 ${S}/scripts/cli_start_arm.sh ${D}/usr/ccsp/cli_start.sh
    install -m 0755 ${S}/scripts/cosa_start_arm.sh ${D}/usr/ccsp/cosa_start.sh

    # we need unix socket path
    echo "unix:path=/var/run/dbus/system_bus_socket" > ${S}/config/ccsp_msg.cfg
    install -m 644 ${S}/config/ccsp_msg.cfg ${D}/usr/ccsp/ccsp_msg.cfg
    install -m 644 ${S}/config/ccsp_msg.cfg ${D}/usr/ccsp/cm/ccsp_msg.cfg
    install -m 644 ${S}/config/ccsp_msg.cfg ${D}/usr/ccsp/mta/ccsp_msg.cfg
    install -m 644 ${S}/config/ccsp_msg.cfg ${D}/usr/ccsp/pam/ccsp_msg.cfg
    install -m 644 ${S}/config/ccsp_msg.cfg ${D}/usr/ccsp/tr069pa/ccsp_msg.cfg

    install -m 0755 ${S}/systemd_units/scripts/ccspSysConfigEarly.sh ${D}/usr/ccsp/ccspSysConfigEarly.sh
    install -m 0755 ${S}/systemd_units/scripts/ccspSysConfigLate.sh ${D}/usr/ccsp/ccspSysConfigLate.sh
    install -m 0755 ${S}/systemd_units/scripts/utopiaInitCheck.sh ${D}/usr/ccsp/utopiaInitCheck.sh
    install -m 0755 ${S}/systemd_units/scripts/ccspPAMCPCheck.sh ${D}/usr/ccsp/ccspPAMCPCheck.sh

    install -m 0755 ${S}/systemd_units/scripts/ProcessResetCheck.sh ${D}/usr/ccsp/ProcessResetCheck.sh
    sed -i -e "s/source \/rdklogger\/logfiles.sh;syncLogs_nvram2/#source \/rdklogger\/logfiles.sh;syncLogs_nvram2/g" ${D}/usr/ccsp/ProcessResetCheck.sh
    # install systemd services
    install -d ${D}${systemd_unitdir}/system
    install -D -m 0644 ${S}/systemd_units/ccspwifiagent.service ${D}${systemd_unitdir}/system/ccspwifiagent.service
    install -D -m 0644 ${S}/systemd_units/CcspCrSsp.service ${D}${systemd_unitdir}/system/CcspCrSsp.service
    install -D -m 0644 ${S}/systemd_units/CcspPandMSsp.service ${D}${systemd_unitdir}/system/CcspPandMSsp.service
    install -D -m 0644 ${S}/systemd_units/PsmSsp.service ${D}${systemd_unitdir}/system/PsmSsp.service
    install -D -m 0644 ${S}/systemd_units/rdkbLogMonitor.service ${D}${systemd_unitdir}/system/rdkbLogMonitor.service
    install -D -m 0644 ${S}/systemd_units/CcspTandDSsp.service ${D}${systemd_unitdir}/system/CcspTandDSsp.service
    install -D -m 0644 ${S}/systemd_units/CcspLMLite.service ${D}${systemd_unitdir}/system/CcspLMLite.service
    install -D -m 0644 ${S}/systemd_units/CcspTr069PaSsp.service ${D}${systemd_unitdir}/system/CcspTr069PaSsp.service
    install -D -m 0644 ${S}/systemd_units/CcspEthAgent.service ${D}${systemd_unitdir}/system/CcspEthAgent.service
    install -D -m 0644 ${S}/systemd_units/notifyComp.service ${D}${systemd_unitdir}/system/notifyComp.service
    install -D -m 0644 ${S}/systemd_units/CcspTelemetry.service ${D}${systemd_unitdir}/system/CcspTelemetry.service

    #rfc service file
    install -D -m 0644 ${S}/systemd_units/rfc.service ${D}${systemd_unitdir}/system/rfc.service

    install -D -m 0644 ${S}/systemd_units/ProcessResetDetect.service ${D}${systemd_unitdir}/system/ProcessResetDetect.service
    install -D -m 0644 ${S}/systemd_units/ProcessResetDetect.path ${D}${systemd_unitdir}/system/ProcessResetDetect.path

    # Install wrapper for breakpad (disabled to support External Source build)
    #install -d ${D}${includedir}/ccsp
    #install -m 644 ${S}/source/breakpad_wrapper/include/breakpad_wrapper.h ${D}${includedir}/ccsp

    # Modify CcspCrSsp service to use forking type instead of notify
    sed -i 's/NotifyAccess=.*/#NotifyAccess=main/g' ${D}${systemd_unitdir}/system/CcspCrSsp.service
    sed -i 's/notify.*/forking/g' ${D}${systemd_unitdir}/system/CcspCrSsp.service

    # Copy rfc.properties into nvram and customize rfc service
    sed -i '/ExecStartPre/ a\ExecStartPre=-/bin/cp /etc/rfc.properties /nvram/' ${D}${systemd_unitdir}/system/rfc.service
    sed -i 's#${PARODUS_START_LOG_FILE}#/rdklogs/logs/dcmrfc.log#g' ${D}${systemd_unitdir}/system/rfc.service
    sed -i 's/rfc.service /RFCbase.sh /g' ${D}${systemd_unitdir}/system/rfc.service
    # Reduce sleep time to 12 seconds
    sed -i 's/300/12/g' ${D}${systemd_unitdir}/system/rfc.service

    # Remove pre execution script validation from Psm service
    sed -i "/log_psm.db.sh/d" ${D}${systemd_unitdir}/system/PsmSsp.service

    # Add utopia init check to CcspPandMSsp service
    sed -i "/device.properties/a ExecStartPre=/bin/sh -c '(/usr/ccsp/utopiaInitCheck.sh)'" ${D}${systemd_unitdir}/system/CcspPandMSsp.service

    # Add bridge mode script to wifi agent service
    sed -i "/PROCESS_RESTART_LOG/a ExecStartPost=/bin/sh -c '(/usr/ccsp/wifi/bridge_mode.sh)'" ${D}${systemd_unitdir}/system/ccspwifiagent.service

    # Telemetry support - add environment files and customize execution
    sed -i "/Type=oneshot/a EnvironmentFile=\/etc/\device.properties" ${D}${systemd_unitdir}/system/CcspTelemetry.service
    sed -i "/EnvironmentFile=\/etc\/device.properties/a EnvironmentFile=\/etc\/dcm.properties" ${D}${systemd_unitdir}/system/CcspTelemetry.service
    sed -i "/EnvironmentFile=\/etc\/dcm.properties/a ExecStartPre=\/bin\/sh -c '\/bin\/touch \/rdklogs\/logs\/dcmscript.log'" ${D}${systemd_unitdir}/system/CcspTelemetry.service
    sed -i "s/ExecStart=\/bin\/sh -c '\/lib\/rdk\/dcm.service \&'/ExecStart=\/bin\/sh -c '\/lib\/rdk\/StartDCM.sh \>\> \/rdklogs\/logs\/telemetry.log \&'/g" ${D}${systemd_unitdir}/system/CcspTelemetry.service
    sed -i "s/wan-initialized.target/multi-user.target/g" ${D}${systemd_unitdir}/system/CcspTelemetry.service

     install -d ${D}${base_libdir}/rdk

#WanManager - RdkWanManager.service
     DISTRO_WAN_ENABLED='${@bb.utils.contains("DISTRO_FEATURES", "rdkb_wan_manager", "true", "false", d)}'
     if [ "$DISTRO_WAN_ENABLED" = 'true' ]; then
     install -D -m 0644 ${S}/systemd_units/RdkWanManager.service \
         ${D}${systemd_unitdir}/system/RdkWanManager.service
     sed -i "/ExecStop=/iTimeoutStopSec=1" \
         ${D}${systemd_unitdir}/system/RdkWanManager.service
     sed -i "/ExecStop=/d" \
         ${D}${systemd_unitdir}/system/RdkWanManager.service
     sed -i "s/After=CcspCrSsp.service/After=CcspCrSsp.service utopia.service PsmSsp.service/g" \
         ${D}${systemd_unitdir}/system/RdkWanManager.service
     sed -i "s/CcspPandMSsp.service/CcspCrSsp.service CcspPandMSsp.service/g" \
         ${D}${systemd_unitdir}/system/CcspEthAgent.service

     if ${@bb.utils.contains('DISTRO_FEATURES', 'no_mta_support', 'true', 'false', d)}; then
       echo no_mta_support is set 
     else
       echo no_mta_support is not set
       
       # Start CcspMtaAgent by default
       install -m 0644 ${S}/systemd_units/CcspMtaAgentSsp.service \
           ${D}${systemd_unitdir}/system
       # The following should replace above if TVM should be started by default
       # install -D -m 0644 ${WORKDIR}/JsonHalServerVoice.service \
       #     ${D}${systemd_unitdir}/system/JsonHalServerVoice.service
       # install -D -m 0644 ${WORKDIR}/RdkTelcoVoiceManager.path \
       #     ${D}${systemd_unitdir}/system/RdkTelcoVoiceManager.path
       # install -D -m 0644 ${S}/systemd_units/RdkTelcoVoiceManager.service \
       #     ${D}${systemd_unitdir}/system/RdkTelcoVoiceManager.service
       # sed -i "/ExecStop=/aTimeoutStopSec=1" \
       #     ${D}${systemd_unitdir}/system/RdkTelcoVoiceManager.service
     fi

     install -D -m 0644 ${WORKDIR}/utopia.service \
         ${D}${systemd_unitdir}/system/utopia.service
     install -D -m 0644 ${S}/systemd_units/RdkVlanManager.service \
         ${D}${systemd_unitdir}/system/RdkVlanManager.service
     install -D -m 0644 ${S}/systemd_units/RdkPppManager.service \
         ${D}${systemd_unitdir}/system/RdkPppManager.service
     sed -i "/ExecStop=/c\ExecStop=\/usr\/bin\/killall pppd" \
         ${D}${systemd_unitdir}/system/RdkPppManager.service
     install -D -m 0644 ${S}/systemd_units/RdkFwUpgradeManager.service \
         ${D}${systemd_unitdir}/system/RdkFwUpgradeManager.service

     install -D -m 0644 ${S}/systemd_units/RdkVlanManager.service \
         ${D}${systemd_unitdir}/system/RdkVlanManager.service
     sed -i "s/After=CcspCrSsp.service/After=CcspCrSsp.service PsmSsp.service /g" \
         ${D}${systemd_unitdir}/system/RdkVlanManager.service
     fi

     # Standard output type syslog+console is obsolete, automatically updating to journal+console
     sed -i "s/StandardOutput=syslog+console/StandardOutput=journal+console/g" \
         ${D}${systemd_unitdir}/system/utopia.service

    BRCM_TC_CONFIG_ENABLED='${@bb.utils.contains("BRCM_DRIVER_TC", "y", "true", "false", d)}'
    if [ "$DISTRO_WAN_ENABLED" = 'true' ]; then
        install -D -m 0644 ${WORKDIR}/broadcom-tc-config.service \
            ${D}${systemd_unitdir}/system/broadcom-tc-config.service
    fi

    # Do what disable_systemd_restart_param.sh do when install rather than runtime
    sed -i "s/^Restart=always/#Restart=always/g" ${D}${systemd_unitdir}/system/CcspCrSsp.service
    sed -i "s/^Restart=always/#Restart=always/g" ${D}${systemd_unitdir}/system/CcspEthAgent.service
    sed -i "s/^Restart=always/#Restart=always/g" ${D}${systemd_unitdir}/system/CcspLMLite.service
    sed -i "s/^Restart=always/#Restart=always/g" ${D}${systemd_unitdir}/system/CcspPandMSsp.service
    sed -i "s/^Restart=always/#Restart=always/g" ${D}${systemd_unitdir}/system/CcspTr069PaSsp.service
    sed -i "s/^Restart=always/#Restart=always/g" ${D}${systemd_unitdir}/system/PsmSsp.service
    sed -i "s/^Restart=always/#Restart=always/g" ${D}${systemd_unitdir}/system/ccspwifiagent.service
}

SYSTEMD_SERVICE:${PN} += " \
    ccspwifiagent.service \
    CcspCrSsp.service \
    CcspPandMSsp.service \
    PsmSsp.service \
    rdkbLogMonitor.service \
    CcspTandDSsp.service \
    CcspLMLite.service \
    CcspTr069PaSsp.service \
    CcspEthAgent.service \
    ProcessResetDetect.path \
    ProcessResetDetect.service \
    rfc.service \
    CcspTelemetry.service \
    notifyComp.service \
    ${@bb.utils.contains('DISTRO_FEATURES', 'rdkb_wan_manager', 'RdkWanManager.service RdkVlanManager.service RdkPppManager.service utopia.service', '', d)} \
    ${@bb.utils.contains('DISTRO_FEATURES', 'fwupgrade_manager', 'RdkFwUpgradeManager.service', '', d)} \
    ${@bb.utils.contains('BRCM_DRIVER_TC', 'y', 'broadcom-tc-config.service', '', d)} \
"

# Start CcspMtaAgent by default
SYSTEMD_SERVICE:${PN} += " \
    ${@bb.utils.contains('DISTRO_FEATURES', 'no_mta_support', '', 'CcspMtaAgentSsp.service', d)} \
"
# The following should replace above if TVM should be started by default
# SYSTEMD_SERVICE:${PN} += " \
#     ${@bb.utils.contains('DISTRO_FEATURES', 'no_mta_support', '', 'JsonHalServerVoice.service RdkTelcoVoiceManager.path', d)} \
# "

FILES:${PN}:append = " \
    /usr/ccsp/ccspSysConfigEarly.sh \
    /usr/ccsp/ccspSysConfigLate.sh \
    /usr/ccsp/utopiaInitCheck.sh \
    /usr/ccsp/ccspPAMCPCheck.sh \
    /usr/ccsp/ProcessResetCheck.sh \
    ${base_libdir}/rdk/if_check.sh \
    ${base_libdir}/rdk/brlan0_check.sh \
    ${systemd_unitdir}/system/ccspwifiagent.service \
    ${systemd_unitdir}/system/CcspCrSsp.service \
    ${systemd_unitdir}/system/CcspPandMSsp.service \
    ${systemd_unitdir}/system/PsmSsp.service \
    ${systemd_unitdir}/system/rdkbLogMonitor.service \
    ${systemd_unitdir}/system/CcspTandDSsp.service \
    ${systemd_unitdir}/system/CcspLMLite.service \
    ${systemd_unitdir}/system/CcspTr069PaSsp.service \
    ${systemd_unitdir}/system/CcspEthAgent.service \
    ${systemd_unitdir}/system/notifyComp.service \
    ${systemd_unitdir}/system/ProcessResetDetect.path \
    ${systemd_unitdir}/system/ProcessResetDetect.service \
    ${systemd_unitdir}/system/logagent.service \
    ${systemd_unitdir}/system/rfc.service \
    ${systemd_unitdir}/system/CcspTelemetry.service \
    ${systemd_unitdir}/system/broadcom-tc-config.service \
"

# Conditionally add voice service relatd files
# Start CcspMtaAgent by default
FILES:${PN}:append = " \
    ${@bb.utils.contains('DISTRO_FEATURES', 'no_mta_support', '', \
        '${systemd_unitdir}/system/CcspMtaAgentSsp.service', d)} \
"
# The following should replace above if TVM should be started by default
# FILES:${PN}:append = " \
#     ${@bb.utils.contains('DISTRO_FEATURES', 'no_mta_support', '', \
#         '${systemd_unitdir}/system/RdkTelcoVoiceManager.path \
#          ${systemd_unitdir}/system/JsonHalServerVoice.service', d)} \
# "

# Conditionally add WAN manager related service files
FILES:${PN}:append = " \
    ${@bb.utils.contains('DISTRO_FEATURES', 'rdkb_wan_manager', \
        '${systemd_unitdir}/system/RdkWanManager.service \
         ${systemd_unitdir}/system/utopia.service \
         ${systemd_unitdir}/system/RdkVlanManager.service \
         ${systemd_unitdir}/system/RdkPppManager.service', \
        '', d)} \
"

# Conditionally add firmware upgrade manager service file
FILES:${PN}:append = " \
    ${@bb.utils.contains('DISTRO_FEATURES', 'fwupgrade_manager', \
        '${systemd_unitdir}/system/RdkFwUpgradeManager.service', \
        '', d)} \
"

# Conditionally add Broadcom TC config service file
FILES:${PN}:append = " \
    ${@bb.utils.contains('BRCM_DRIVER_TC', 'y', \
        '${systemd_unitdir}/system/broadcom-tc-config.service', \
        '', d)} \
"

