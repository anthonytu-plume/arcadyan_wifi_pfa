EXTRA_OECONF:remove:kirkstone = " --with-ccsp-platform=bcm --with-ccsp-arch=arm "

# Consumer SDK: libhal_platform.so (.shipped binary) has unresolved references to proprietary
# BCA libs (libcms_util.so, libdevctl.so, etc.) absent from the consumer sysroot.
# rdkxdslmanager links against libhal_platform.so, so those transitive deps become visible to
# the linker.  --allow-shlib-undefined defers their resolution to runtime on the target device.
LDFLAGS:append = " ${@'-Wl,--allow-shlib-undefined' if d.getVar('BCASDK_CONSUMER') else ''}"
