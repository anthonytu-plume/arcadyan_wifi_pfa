FILESEXTRAPATHS:prepend := "${BCASDK_ROOT}/userspace/public/libs/libnl:"

SRC_URI += "file://libnl-3.5.0.patch; \
           "
do_install:append () {
    # the application dpid depends the netlink-private headers
    if [[ ${BUILD_DPI} == "y" ]]; then
        cp -r ${S}/include/netlink-private ${D}${includedir}
        cp ${S}/../build/lib/defs.h ${D}${includedir}
    fi
}
