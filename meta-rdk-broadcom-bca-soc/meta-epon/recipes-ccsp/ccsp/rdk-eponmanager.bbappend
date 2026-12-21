EXTRA_OECONF:remove = "--enable-telemetry2-0 --disable-telemetry2-0"
EXTRA_OECONF:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'telemetry2_0', '--enable-telemetry', '--disable-telemetry', d)}"
