# meta-plume override for the upstream ccsp-one-wifi-libwebconfig recipe.
#
# Both ccsp-one-wifi and ccsp-one-wifi-libwebconfig consume the SAME
# rdkcentral/OneWifi git tree, so the same Plume CORE-<id> patches
# must be applied here too -- otherwise libwebconfig would build
# against an unpatched include/wifi_base.h while ccsp-one-wifi builds
# against the patched copy, and downstream consumers of the installed
# wifi_base.h header would see two different versions depending on
# which recipe staged it last.
#
# Source policy: external rdkcentral/OneWifi only -- no internal
# plume-design fork. SRCREV is pinned to the same develop-branch SHA
# used by ccsp-one-wifi.bbappend; bump both files together.

# Pick up the Plume patches from this layer's files/ folder, which is
# shared with ccsp-one-wifi.bbappend.
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# Override the base recipe's main-branch URL with the develop branch.
# Note that the base .bb fetches with name=libwebconfig, so the remove
# string must match that exactly -- if it doesn't, the original main
# URL silently survives and bitbake ends up cloning both branches.
SRC_URI:remove     = "git://github.com/rdkcentral/OneWifi.git;protocol=https;branch=main;name=libwebconfig"
SRC_URI           += "git://github.com/rdkcentral/OneWifi.git;protocol=https;branch=develop;name=libwebconfig"

# Pin OneWifi to the same develop-branch SHA as ccsp-one-wifi.bbappend.
# Keep this in sync; the patch set in files/ is verified against this
# exact SHA.
SRCREV_libwebconfig = "882cddf69f5dd1f501de1dd5102625544960cb28"

# Same Plume patches as ccsp-one-wifi.bbappend. Applied in SRC_URI
# order against ${WORKDIR}/git, the unpacked OneWifi tree.

# Same upstream-hotfix as ccsp-one-wifi.bbappend (see comment there).
# libwebconfig builds against the same OneWifi tree, so the hotfix
# must be applied here too. DROP when upstream defines the macro.
SRC_URI += " \
    file://CORE-1194-easymesh-onboarding-using-wps-pbc.patch \
    file://CORE-1836-em-wps-fh-hack-wpa2-personal-disable-mlo.patch \
    file://CORE-1183-implement-onewifilib-gaps-ap-sta-metrics.patch \
    file://CORE-1648-controller-initiated-steering-using-rbus.patch \
    file://CORE-2027-fix-rbus-method-null-inparams.patch \
    file://CORE-732-onewifi-backhaul-optimisation.patch \
    file://CORE-2062-onewifi-scanresult-bus-name-and-schema.patch \
    file://CORE-2464-Fix-bus-remove-issue-while-removing-DM.patch \
    file://CORE-2224-Create-proper-duplicate-node-while-insertion.patch \
    file://CORE-2240-onewifi-ap-metrics-heap-overflow.patch \
    file://CORE-2489-onewifi-bsta-disallow-policy.patch \
    file://CORE-2490-libwebconfig-hitless.patch \
    file://CORE-2850-onewifi-dedicated-onboarding-vaps.patch \
    file://CORE-2850-onewifi-onboarding-subdoc-decode.patch \
    file://CORE-2942-onewifi-network-ssid-schema.patch \
"

# Preserved from the previous libwebconfig bbappend.
CFLAGS:append = " -Wno-enum-conversion"
CFLAGS:append = " ${@bb.utils.contains('DISTRO_FEATURES', 'em_extender', '', bb.utils.contains('DISTRO_FEATURES', 'em_wps_support', ' -DUWM_CTRL_WPS_SUPPORT ', '', d), d)}"
