# Override the Add_ipv6_changes.patch shipped by
# meta-cmf-bananapi/meta-rdk-mtk-bpir4/recipes-ccsp/hal/files/Add_ipv6_changes.patch
# with our locally fixed version. Keeping all device customizations in
# meta-plume avoids touching upstream meta layers.
#
# meta-plume has BBFILE_PRIORITY 100, so its FILESEXTRAPATHS prepend wins over
# meta-cmf-bananapi (default priority 5). The bitbake fetcher therefore picks
# up Add_ipv6_changes.patch from this layer first.

FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# CORE-1783: Read a unique, persistent, OS-agnostic serial number from
# Jaguar's OTP (/nvram/serial_number.txt, provisioned by rdkmmap) instead
# of deriving it from the interface MAC address. Applied on top of the
# vendor bpi_serial_no_fix.patch carried by meta-cmf-bananapi.
SRC_URI:append = " file://CORE-1783-read-sn-from-otp-with-rdkmmap.patch"

