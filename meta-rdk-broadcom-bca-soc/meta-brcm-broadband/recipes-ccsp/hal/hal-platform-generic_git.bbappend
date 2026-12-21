require hal_brcm_com.inc

# package_qa: Same rationale as hal-ethsw-generic: libhal_platform.so is packaged into ${PN}
# (FILES_SOLIBSDEV cleared; see below). That layout triggers dev-so and ldflags from insane.bbclass
# for both full SDK and consumer .shipped binaries—skip in every configuration.
INSANE_SKIP:${PN} += "ldflags dev-so"

# By default, Yocto's packaging rules put unversioned *.so files into the
# ${PN}-dev package, meaning our custom libbcm_*.so symlinks (required
# by components like CcspPandMSsp) get left out of the final rootfs.
# The following two lines prevent this by clearing FILES_SOLIBSDEV
# and moving all .so files back into the main ${PN} package.
FILES_SOLIBSDEV = ""
FILES:${PN} += "${libdir}/*.so"

FILESEXTRAPATHS:prepend := "${THISDIR}/hal-platform-generic:${BCASDK_ROOT}/packages/common/RDK:"

SRC_URI += "file://bcm_platform_hal; \
            file://Makefile.am.patch; "

python do_patch:append() {
    import os, glob
    s_dir = d.getVar('S')
    workdir = d.getVar('WORKDIR')
    bb.plain(f"Brcm's hal patch:append with S as {s_dir}")
    bcm_platform_hal_path = os.path.join(workdir, 'bcm_platform_hal')

    if os.path.isfile(os.path.join(bcm_platform_hal_path, 'platform_hal_oem.c')):
        os.system(f"rm -f {s_dir}/platform_hal.c")
        os.system(f"cp -a {bcm_platform_hal_path}/platform_hal_oem.c {s_dir}/")
        os.system(f"cp -a {bcm_platform_hal_path}/platform_hal_soc.c {s_dir}/")
        os.system(f"cp -a {bcm_platform_hal_path}/platform_hal_sw.c  {s_dir}/")
        os.system(f"cp -a {bcm_platform_hal_path}/platform_hal_macsec.c {s_dir}/")
    else:
        shipped = glob.glob(os.path.join(bcm_platform_hal_path, '*.shipped'))
        if shipped:
            bb.plain(f"Consumer SDK: installing .shipped binary {shipped[0]}")
            os.system(f"cp {shipped[0]} {s_dir}/libhal_platform.so")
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
        install -m 0755 ${S}/libhal_platform.so ${D}${libdir}/libhal_platform.so.0.0.0
        ln -sf libhal_platform.so.0.0.0 ${D}${libdir}/libhal_platform.so.0
        ln -sf libhal_platform.so.0.0.0 ${D}${libdir}/libhal_platform.so
        
        # The pre-compiled Broadcom .shipped binary has an internal SONAME of
        # libbcm_platform_hal.so. We must provide a symlink matching the SONAME
        # so the runtime dynamic linker can successfully load it for components 
        # (like CcspPandMSsp) that linked against the HAL.
        ln -sf libhal_platform.so.0.0.0 ${D}${libdir}/libbcm_platform_hal.so
        exit 0
    fi
}

