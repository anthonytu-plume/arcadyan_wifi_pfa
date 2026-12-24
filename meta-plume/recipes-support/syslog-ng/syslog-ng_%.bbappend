# CORE-3142: add a conf.d drop-in directory to the syslog-ng configuration, so
# packages can contribute configuration without editing syslog-ng.conf. Needed
# for container logging: cthulhu (LCM) links its syslog-ng glue file into
# conf.d from its own package, so the drop-in is present only on images that
# install cthulhu. An @include glob that matches nothing is silently skipped
# (lib/cfg-lexer.c), so an empty or missing conf.d is harmless.
DEPENDS += "tar-native"

do_install:append() {
    echo '@include "${sysconfdir}/${BPN}/conf.d/*.conf"' >> ${D}${sysconfdir}/${BPN}/${BPN}.conf
}
