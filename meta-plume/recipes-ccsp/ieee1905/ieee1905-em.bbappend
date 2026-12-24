FILESEXTRAPATHS:prepend := "${THISDIR}/files/:"

# Plume overrides for ieee1905-em crate lockfile (full replacement of upstream
# includes/ieee1905_dependencies.inc lives under this layer).
SRCREV = "9856eb9feb5894fe7f33bd9dd0907cef65dd3fb4"
#PV = "v0.7.0"
require ${THISDIR}/includes/ieee1905_dependencies.inc

RUSTFLAGS += "-L ${STAGING_LIBDIR} -l rbus --cfg tokio_unstable"
CARGO_BUILD_FLAGS += " --features=rbus"

SRC_URI += " \
    file://0001-topology-discovery-sdu-fallback.patch \
    "
