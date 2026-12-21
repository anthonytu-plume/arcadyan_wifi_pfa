require hal_brcm_com.inc

DEPENDS += "curl"
do_unpack[deptask] = "do_deploy"

# package_qa: Same rationale as hal-ethsw-generic / hal-platform-generic: this HAL ships
# Broadcom libbcm_fwupgrade_hal.so (built from source or from .shipped in consumer). We
# force shared libs into ${PN} via FILES_SOLIBSDEV="" below, which triggers "dev-so"
# (unversioned .so in non-dev package) and often "ldflags" (link flags differ from OE
# defaults). Apply the skip for all builds: full-source and consumer use the same
# packaging, so the same QA noise appears in both—not only when BCASDK_CONSUMER is set.
INSANE_SKIP:${PN} += "ldflags dev-so"

# By default, Yocto's packaging rules put unversioned *.so files into the
# ${PN}-dev package, meaning our custom libbcm_*.so symlinks (required
# by components like CcspPandMSsp) get left out of the final rootfs.
# The following two lines prevent this by clearing FILES_SOLIBSDEV
# and moving all .so files back into the main ${PN} package.
FILES_SOLIBSDEV = ""
FILES:${PN} += "${libdir}/*.so"

CFLAGS:append = " \
    -I${includedir}/curl \
"

TARGET_LDFLAGS += " \
    -lcurl \
"


FILESEXTRAPATHS:prepend := "${THISDIR}/hal-fwupgrade:${BCASDK_ROOT}/packages/common/RDK:"

SRC_URI += "file://bcm_fwupgrade_hal;"

python do_patch:append() {
    import os, glob
    s_dir = d.getVar('S')
    workdir = d.getVar('WORKDIR')
    bcm_fwupgrade_hal_path = os.path.join(workdir, 'bcm_fwupgrade_hal')

    if os.path.isfile(os.path.join(bcm_fwupgrade_hal_path, 'fwupgrade_hal.c')):
        # Full SDK: replace upstream source with Broadcom implementation
        os.system(f"rm -f {s_dir}/fwupgrade_hal.c")
        bb.plain(f"Brcm's hal patch:append with S as {s_dir}")
        os.system(f"cp -av {bcm_fwupgrade_hal_path}/*.c {s_dir}/")
    else:
        # Consumer SDK: use .shipped pre-built binary instead of compiling
        shipped = glob.glob(os.path.join(bcm_fwupgrade_hal_path, '*.shipped'))
        if shipped:
            bb.plain(f"Consumer SDK: installing .shipped binary {shipped[0]}")
            os.system(f"cp {shipped[0]} {s_dir}/libfw_upgrade.so")
            with open(os.path.join(s_dir, '.shipped_consumer'), 'w') as f:
                f.write(shipped[0])
}

do_compile:prepend() {
    if [ -f "${S}/.shipped_consumer" ]; then
        bbnote "Consumer SDK: skipping compilation, using .shipped binary"
        exit 0
    fi
}

do_install:prepend() {
    if [ -f "${S}/.shipped_consumer" ]; then
        install -d ${D}${libdir}
        install -m 0755 ${S}/libfw_upgrade.so ${D}${libdir}/libfw_upgrade.so.0.0.0
        ln -sf libfw_upgrade.so.0.0.0 ${D}${libdir}/libfw_upgrade.so.0
        ln -sf libfw_upgrade.so.0.0.0 ${D}${libdir}/libfw_upgrade.so

        # The pre-compiled Broadcom .shipped binary has an internal SONAME of
        # libbcm_fwupgrade_hal.so. We must provide a symlink matching the SONAME
        # so the runtime dynamic linker can successfully load it for components
        # (like CcspPandMSsp via libtr181.so) that linked against the HAL.
        ln -sf libfw_upgrade.so.0.0.0 ${D}${libdir}/libbcm_fwupgrade_hal.so

        # Exit early to prevent the default autotools do_install from running,
        # which would attempt to run 'make install' and fail since we skipped compilation.
        exit 0
    fi
}

