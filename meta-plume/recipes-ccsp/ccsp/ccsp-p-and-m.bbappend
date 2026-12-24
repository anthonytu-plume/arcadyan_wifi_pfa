# meta-plume override for the upstream ccsp-p-and-m (CcspPandM) recipe.
#
# Source policy: build directly off the upstream provisioning-and-management
# clone pulled by the base recipe. Every Plume change is carried as a quilt
# patch in this layer's files/ folder, named CORE-<id>-<slug>.patch so each
# patch is uniquely tied to a single tracked feature/bug.

# Look in this layer's files/ folder for the patches listed in SRC_URI.
FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# CORE-1783: Force an OS-agnostic OUI (7E0C43) on Banana Pi R4 so the
# EasyMesh EID uses the default `os` schema instead of `self`. On this
# platform both _PLATFORM_BANANAPI_R4_ and _COSA_BCM_ARM_ are defined,
# so the patch adds the BananaPi branch first in the #if chain.
SRC_URI:append = " file://CORE-1783-os-agnostic-eid-oui.patch"

# CORE-2441: Device.DeviceInfo.ProcessStatus.CPUUsage reported roughly a
# quarter of the real figure on the 4-core BPI-4. The aggregate "cpu" line in
# /proc/stat already sums every core, so the derived percentage must not be
# divided by the core count a second time. Also computes the percentage in
# floating point instead of truncating, drops the artificial 1% floor, and
# caches the previous sample so reading the parameter no longer blocks the
# caller for a second.
#SRC_URI:append = " file://CORE-2441-fix-cpu-usage-reporting.patch"

# CORE-2221: DNS Client/Relay getters, Pool Status, Pool.Option hexBinary.
SRC_URI:append = " file://CORE-2221-p-and-m-tr181.patch"

# CORE-2770: Device.Time.LocalTimeZone was stored but never applied, so the
# device stayed on UTC. PandM now writes the zone as a TZif file to
# /run/localtime; glibc reads /etc/localtime, which links there.
SRC_URI:append = " file://CORE-2770-apply-local-time-zone.patch"

do_install:append() {
    install -d ${D}${sysconfdir}
    ln -sf /run/localtime ${D}${sysconfdir}/localtime
}

FILES:${PN} += "${sysconfdir}/localtime"
