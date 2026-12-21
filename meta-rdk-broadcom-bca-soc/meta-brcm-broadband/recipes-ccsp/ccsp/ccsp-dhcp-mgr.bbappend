require ccsp_common_brcm.inc

CFLAGS:append:kirkstone = " -fcommon -Wno-error=implicit-function-declaration"
LDFLAGS:append:aarch64 = " -lnanomsg "
FILES:${PN} += " /lib/systemd/system "

do_install:append () {
    if ${@bb.utils.contains('DISTRO_FEATURES', 'dhcp_manager', 'false', 'true', d)}; then
        rm -rf ${D}${systemd_unitdir}/system
    fi
}
