# CORE-1953: Stop Utopia's firewall from spamming the serial console
# with raw stderr debug prints on every rule rebuild
# ("-- prepare_enabled_ipv4_firewall isWanServiceReady=N").
#
# The fix rewrites those stray fprintf(stderr, ...) lines in firewall.c
# to use the file's own FIREWALL_DEBUG macro (no-op unless FW_DEBUG is
# defined, otherwise routed via firewall_log).

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = " file://fix-firewall-debug.py"

# Piggy-back on the existing do_filogic_patches task from
# meta-cmf-filogic's utopia.bbappend, which runs after do_unpack and
# before do_compile. bbappends stack, so our _append runs after the
# filogic patches are applied to ${S}.
do_filogic_patches:append() {
    python3 ${WORKDIR}/fix-firewall-debug.py ${S}/source/firewall/firewall.c
}

# The FSM container in LCM bind-mounts /tmp/.ipt, the iptables-restore input
# that the firewall rewrites in place on each rebuild, and watches it to apply
# its FLC rules again. The firewall first writes the file after Cthulhu starts
# containers at boot, so tmpfiles creates it early. Mode 0666 is the mode that
# the firewall uses when it creates the file itself.
SRC_URI:append = " file://utopia-fsm-tmpfiles.conf"

do_install:append() {
    install -d ${D}${nonarch_libdir}/tmpfiles.d
    install -m 0644 ${WORKDIR}/utopia-fsm-tmpfiles.conf ${D}${nonarch_libdir}/tmpfiles.d/utopia-fsm.conf
}

FILES:${PN} += "${nonarch_libdir}/tmpfiles.d/utopia-fsm.conf"
