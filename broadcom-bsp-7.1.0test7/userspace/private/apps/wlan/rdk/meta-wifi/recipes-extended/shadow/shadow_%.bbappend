# Fix shadow configuration warnings for SYSLOG_SU_ENAB and SYSLOG_SG_ENAB

do_install_append() {
    # Remove unsupported syslog options from login.defs
    if [ -f ${D}${sysconfdir}/login.defs ]; then
        sed -i '/^SYSLOG_SU_ENAB/d' ${D}${sysconfdir}/login.defs
        sed -i '/^SYSLOG_SG_ENAB/d' ${D}${sysconfdir}/login.defs
    fi
}
