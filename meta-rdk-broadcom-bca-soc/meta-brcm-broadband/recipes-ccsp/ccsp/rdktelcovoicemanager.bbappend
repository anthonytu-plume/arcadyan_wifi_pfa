EXTRA_OECONF:remove:kirkstone = " --with-ccsp-platform=bcm --with-ccsp-arch=arm "

# Consumer SDK: libhal_platform.so (.shipped binary) has unresolved references to proprietary
# BCA libs absent from the consumer sysroot.  WiFi CFLAGS activate code paths that call
# platform HAL functions, making those transitive deps visible to the linker.
LDFLAGS:append = " ${@'-Wl,--allow-shlib-undefined' if d.getVar('BCASDK_CONSUMER') else ''}"

FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"
SRC_URI:append = " \
    file://telcovoice_config_default_v2.patch  \
    file://telcovoicemgr_nw_monitor.c.patch \
    file://createChecksumFile-use-current-config-path.patch \
"

do_install:append () {
    # This folder is required by TVM to store local configuration data.
    install -d ${D}/opt/secure
}

FILES:${PN} += " \
    /opt/secure \
"

