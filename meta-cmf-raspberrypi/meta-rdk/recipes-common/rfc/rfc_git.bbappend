do_install_append() {
        #Set the RFC_CONFIG_SERVER_URL by sed 
        sed -i -e 's/RFC_CONFIG_SERVER_URL=.*$/RFC_CONFIG_SERVER_URL=https:\/\/xconf.rdkcentral.com\/featureControl\/getSettings/' ${D}${sysconfdir}/rfc.properties
        sed -i 's/export RFC_RAM_PATH/RFC_RAM_PATH/g' ${D}${sysconfdir}/rfc.properties
        sed -i 's/export RFC_LIST_FILE_NAME_PREFIX/RFC_LIST_FILE_NAME_PREFIX/g' ${D}${sysconfdir}/rfc.properties
        sed -i 's/export RFC_LIST_FILE_NAME_SUFFIX/RFC_LIST_FILE_NAME_SUFFIX/g' ${D}${sysconfdir}/rfc.properties
        sed -i 's/export RFC_PATH/RFC_PATH/g' ${D}${sysconfdir}/rfc.properties
}

