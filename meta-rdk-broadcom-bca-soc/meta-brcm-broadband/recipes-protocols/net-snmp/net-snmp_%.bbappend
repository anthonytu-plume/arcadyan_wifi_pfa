FILESEXTRAPATHS:prepend := "${THISDIR}:"
SRC_URI += "file://0001-brcm-to-avoid-tremendous-calls-of-ksetting.patch"

SRC_URI:remove:broadband = " \
  file://CiscoXB3-2774.patch \
"
