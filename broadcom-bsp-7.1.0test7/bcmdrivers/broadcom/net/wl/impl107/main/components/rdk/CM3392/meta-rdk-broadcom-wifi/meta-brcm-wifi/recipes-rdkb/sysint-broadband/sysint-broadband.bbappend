RDK_ONEWIFI_ENABLED = "${@bb.utils.contains('DISTRO_FEATURES', 'OneWifi', 'true', 'false', d)}"
do_install:append() {
    if [ ${RDK_ONEWIFI_ENABLED} = "true" ]; then
        echo "OneWiFiEnabled=true" >> ${D}${sysconfdir}/device.properties
    fi
}
