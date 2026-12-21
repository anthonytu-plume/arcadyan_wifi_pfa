do_install:append() {
    # Standard output type syslog+console is obsolete, automatically updating to journal+console
    echo "+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++"
    for service in ${SYSTEMD_SERVICE:${PN}}; do
        sed -i "s/^StandardOutput=.*/StandardOutput=journal+console/g" ${D}${systemd_unitdir}/system/$service
    done

}
