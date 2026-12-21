# Consumer SDK: libhal_platform.so (.shipped binary) has unresolved references to proprietary
# BCA libs absent from the consumer sysroot.  WiFi CFLAGS activate code paths that call
# platform HAL functions, making those transitive deps visible to the linker.
LDFLAGS:append = " ${@'-Wl,--allow-shlib-undefined' if d.getVar('BCASDK_CONSUMER') else ''}"

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"

SRC_URI:append = " \
    file://0001-to-fix-compilation-error.patch \
    file://0002-brcm-avoid-reinit-voice.patch \
    file://0003-brcm-support-selfheal.patch \
    file://0004-brcm-enable-speedtest.patch \
    file://0005-brcm-traceroute-on-brlan0.patch \
    file://0006-brcm-traceroute-icmp-errorcode.patch \
    file://0007-brcm-traceroute-fix-parse.patch \
    file://0008-brcm-fix-udpecho-interface-binding.patch \
    file://speedtest.sh \
"

do_install:append () {
    # Test and Diagonastics XML
    # install -m 644 ${S}/config/TestAndDiagnostic_arm.XML ${D}/usr/ccsp/tad/TestAndDiagnostic.XML
    install -m 644 ${S}/scripts/selfheal_reset_counts.sh ${D}/usr/ccsp/tad/selfheal_reset_counts.sh
    install -m 0755 ${S}/scripts/selfheal_aggressive.sh ${D}/usr/ccsp/tad
    install -m 0664 ${S}/scripts/log_*.sh ${D}/usr/ccsp/tad
    install -m 0664 ${S}/scripts/uptime.sh ${D}/usr/ccsp/tad
    sed -i "/corrective_action.sh/a source /lib/rdk/t2Shared_api.sh" ${D}/usr/ccsp/tad/log_mem_cpu_info.sh
    sed -i "/corrective_action.sh/a source /lib/rdk/t2Shared_api.sh" ${D}/usr/ccsp/tad/uptime.sh
    install -m 0755 ${S}/scripts/boot_mode.sh ${D}/usr/ccsp/tad
    install -m 0755 ${S}/scripts/syscfg_recover.sh ${D}/usr/ccsp/tad
    install -m 0755 ${S}/scripts/resource_monitor_recover.sh ${D}/usr/ccsp/tad
    install -m 0755 ${S}/scripts/resource_monitor.sh ${D}/usr/ccsp/tad
    install -m 0755 ${S}/scripts/corrective_action.sh ${D}/usr/ccsp/tad
    install -m 0755 ${S}/scripts/self_heal_connectivity_test.sh ${D}/usr/ccsp/tad
    install -m 0755 ${S}/scripts/speedtest_version.sh ${D}/usr/ccsp/tad
    install -m 0755 ${S}/../speedtest.sh ${D}/usr/ccsp/tad
}

FILES:${PN}-ccsp += " \
    ${prefix}/ccsp/tad/* \
"
