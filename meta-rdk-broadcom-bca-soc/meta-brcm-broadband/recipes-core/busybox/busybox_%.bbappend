
FILESEXTRAPATHS:prepend := "${THISDIR}/${BPN}:"

SRC_URI += " \
    file://nice.cfg \
    file://taskset.cfg \
    file://nc.cfg \
    file://rdk-b.cfg \
    file://0001-to-support-dhcp-session-under-heavy-traffic.patch \
    file://dd.cfg \
    file://disable-lspci.cfg \
  "

SRC_URI:remove = "file://enable_ps_wide.cfg"
SRC_URI:append:broadband = " file://rdk-b.cfg"
SRC_URI:append:extender = " file://timeout.cfg"

do_install:append() {
        rm ${D}${sysconfdir}/syslog.conf
}

FILES:${PN}-syslog:remove = "${sysconfdir}/syslog.conf"

