RDK_BB_APPS_TOOLKIT_CRUNTIME = "LCM"
export RDK_BB_APPS_TOOLKIT_CRUNTIME

PREFERRED_VERSION_libwebsockets_kirkstone = "4.2.2"

DISTRO_FEATURES:remove = " dac"
# CORE-1662: enable network-plugins so LCM ships the network plugin set.
DISTRO_FEATURES:append = " lcm-images lcm-bundles lxc-backend network-plugins"

# CORE-1144: Change WAN Type from DOCSIS to ETHWAN for BananaPi (Ethernet WAN board)
DISTRO_FEATURES:append = " ethwan"
DISTRO_FEATURES:append = " docsis_not_supported"
PACKAGECONFIG:append:pn-lxc = " seccomp"

require conf/distro/include/plume-dl-mirror.inc

# CORE-2369: build-host parallelism / memory-pressure tuning.
require conf/distro/include/plume-build-tuning.inc
