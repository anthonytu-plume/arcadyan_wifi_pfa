do_install:append:onewifi() {
    # Remove any existing OneWiFiEnabled entry to avoid duplicates
    if [ -f ${D}${sysconfdir}/device.properties ]; then
        sed -i '/^OneWiFiEnabled=/d' ${D}${sysconfdir}/device.properties
    fi
    # Add the correct OneWiFiEnabled value
    echo "OneWiFiEnabled=true" >> ${D}${sysconfdir}/device.properties
}

