CFLAGS:append = " -D_PLATFORM_RASPBERRYPI_"

do_install:append () {
    # if meshwifi is not enabled in DISTRO_FEATURES, do not install meshAgent.service
    if ${@bb.utils.contains('DISTRO_FEATURES', 'meshwifi', 'false', 'true', d)}; then
        rm -f ${D}${systemd_unitdir}/system/meshAgent.service
    fi
}

