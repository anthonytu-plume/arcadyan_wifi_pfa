# CORE-3142: make cthulhu's (LCM) syslog-ng glue file take effect, so that
# container /dev/log sockets are created and container logs are redirected to
# the host (/lcm/cthulhu/syslogng/logs/<uuid>/messages), as on prplOS.
#
# cthulhu already installs /etc/amx/cthulhu/syslog-ng-lcm.conf, which includes
# the per-container configs it generates at runtime, but nothing in the RDK
# syslog-ng configuration references it, so it is never parsed.
#
# Linking it into syslog-ng's drop-in directory (created by the meta-plume
# syslog-ng bbappend) keeps the drop-in part of cthulhu's own package: it is
# present only on images that install cthulhu, and disappears with it. Doing
# the same from the syslog-ng recipe would instead put a cthulhu-specific line
# in every image, as a recipe cannot tell whether another package is installed.
#
# A symlink rather than a copy, so the content stays owned by cthulhu and does
# not have to be kept in sync here.
#
# CORE-3183: rotate the container logs that the above glue produces. The image
# already runs logrotate daily (logrotate.timer) and /etc/logrotate.conf does
# "include /etc/logrotate.d", but no rule covers /lcm, so container logs grow
# unbounded. The rule ships from cthulhu's own package for the same reason as
# the drop-in above: it is only meaningful where cthulhu is installed.
#
# The rule is size-triggered, so how often it is evaluated decides how far a
# container log can overshoot. systemd's logrotate.timer fires only daily, so
# the check is driven from cron.hourly instead, the way the other RDK log jobs
# (log_hourly.sh, log_handle.sh) are scheduled. Utopia's crond runs that
# directory at a MAC-derived minute of every hour.

FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

SRC_URI += "file://logrotate-lcm.conf \
            file://lcm_logrotate.sh"

do_install:append () {
    install -d ${D}${sysconfdir}/syslog-ng/conf.d
    ln -sf ${sysconfdir}/amx/cthulhu/syslog-ng-lcm.conf \
           ${D}${sysconfdir}/syslog-ng/conf.d/10-lcm.conf

    install -d ${D}${sysconfdir}/logrotate.d
    install -m 0644 ${WORKDIR}/logrotate-lcm.conf \
                    ${D}${sysconfdir}/logrotate.d/lcm-containers

    install -d ${D}${sysconfdir}/cron/cron.hourly
    install -m 0755 ${WORKDIR}/lcm_logrotate.sh \
                    ${D}${sysconfdir}/cron/cron.hourly/lcm_logrotate.sh
}

FILES:${PN} += "${sysconfdir}/syslog-ng/conf.d/10-lcm.conf \
                ${sysconfdir}/logrotate.d/lcm-containers \
                ${sysconfdir}/cron/cron.hourly/lcm_logrotate.sh"
