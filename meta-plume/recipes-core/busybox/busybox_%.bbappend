FILESEXTRAPATHS:prepend := "${THISDIR}/busybox:"

SRC_URI:append_broadband = " \
   file://plume-pfa.cfg \
   "
