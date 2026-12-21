do_unpack[deptask] = "do_deploy"

FILESEXTRAPATHS:prepend := "${BCASDK_ROOT}/:iptables:"

SRC_URI += "file://userspace/gpl/apps/iptables/iptables-1.8.13.patch; \
           "



