DEPENDS:append:class-target = " virtual/kernel"
do_unpack[deptask] = "do_deploy"

FILESEXTRAPATHS:prepend := "${THISDIR}:${BCASDK_ROOT}/userspace/gpl/apps/ebtables/:"
CFLAGS += "-I../recipe-sysroot/usr/"

SRC_URI += "file://ebtables-2.0.11.patch; \
            file://0001-include-brcm-extension.patch; \
           "
