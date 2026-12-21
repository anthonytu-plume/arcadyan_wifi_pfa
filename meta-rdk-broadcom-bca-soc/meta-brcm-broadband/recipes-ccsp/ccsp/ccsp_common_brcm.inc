SUMMARY = "common inc for Broadcom"

# It is assumed that all recipes including this inc file have
# included meta-rdk-broadband/recipes-ccsp/ccsp/ccsp_common.inc
#require meta-rdk-broadband/recipes-ccsp/ccsp/ccsp_common.inc

# Add flags to support MAP-T NAT46 Feature
CFLAGS:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'nat46', '-DNAT46_KERNEL_SUPPORT', '', d)}"
CFLAGS:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'nat46', '-DFEATURE_MAPT', '', d)}"

DEPENDS += "breakpad-wrapper"
LDFLAGS += "-lbreakpadwrapper"
LDFLAGS:append:dunfell = " -lpthread -lcrypto -lsafec-3.5.1"

# Consumer SDK: libhal_platform.so (.shipped binary) has unresolved references to proprietary
# BCA libs (libcms_util.so, libdevctl.so, etc.) absent from the consumer sysroot.  Recipes
# that link against libhal_platform.so (directly or via ccsp_common) expose those transitive
# deps to the linker when WiFi CFLAGS (-D_ENABLE_BAND_STEERING_ etc.) activate code paths
# that reference platform HAL functions.  --allow-shlib-undefined defers resolution to runtime.
LDFLAGS:append = " ${@'-Wl,--allow-shlib-undefined' if d.getVar('BCASDK_CONSUMER') else ''}"
