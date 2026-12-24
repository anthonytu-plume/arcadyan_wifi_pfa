do_install:append () {
    sed -i \
        -e 's|^SERVERURL=.*|SERVERURL=https://xmidt-ci.plume.tech:6200/api/v2/device|' \
        -e 's|^WAN_TYPE=.*|WAN_TYPE=ETHWAN|' \
        -e 's|^DOCSIS_SUPPORTED=.*|DOCSIS_SUPPORTED=false|' \
        ${D}${sysconfdir}/device.properties
}
