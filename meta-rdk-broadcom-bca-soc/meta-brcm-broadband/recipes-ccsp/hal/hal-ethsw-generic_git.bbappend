require hal_brcm_com.inc

do_unpack[deptask] = "do_deploy"

# package_qa: These HALs ship Broadcom libbcm_ethsw_hal.so (built from source or from .shipped in
# consumer). We force shared libs into ${PN} via FILES_SOLIBSDEV="" below, which triggers
# "dev-so" (unversioned .so in non-dev package) and often "ldflags" (link flags differ from OE
# defaults). Apply the skip for all builds: full-source and consumer use the same packaging, so
# the same QA noise appears in both—not only when BCASDK_CONSUMER is set.
INSANE_SKIP:${PN} += "ldflags dev-so"

# By default, Yocto's packaging rules put unversioned *.so files into the
# ${PN}-dev package, meaning our custom libbcm_*.so symlinks (required
# by downstream components) get left out of the final rootfs.
# The following two lines prevent this by clearing FILES_SOLIBSDEV
# and moving all .so files back into the main ${PN} package.
FILES_SOLIBSDEV = ""
FILES:${PN} += "${libdir}/*.so"

FILESEXTRAPATHS:prepend := "${THISDIR}/hal-ethsw-generic:${BCASDK_ROOT}/packages/common/RDK:"

SRC_URI += "file://bcm_ethsw_hal; \
            file://Makefile.am.patch; "

CFLAGS:append:brcm-rdpa = " \
    -DSUPPORT_RDPA \
"

CFLAGS:append = " \
    -DSUPPORT_ETH_PWRSAVE \
    -DSUPPORT_ENERGY_EFFICIENT_ETHERNET \
"

CFLAGS:append:brcm968580 = " \
    -DCHIP_6858 \
    -DCONFIG_BCM96858 \
"

CFLAGS:append:brcm968360 = " \
    -DCHIP_6856 \
    -DCONFIG_BCM96856 \
"

CFLAGS:append:brcm968880 = " \
    -DCHIP_68880 \
    -DCONFIG_BCM968880 \
"

CFLAGS:append:brcm963xxx = " \
    -DSUPPORT_DDR_SELF_REFRESH_PWRSAVE \
    -DSUPPORT_ETH_DEEP_GREEN_MODE \
"

CFLAGS:append:brcm963158 = " \
    -DCHIP_63158 \
    -DCONFIG_BCM963158 \
"

CFLAGS:append:brcm963178 = " \
    -DCHIP_63178 \
    -DCONFIG_BCM963178 \
"

CFLAGS:append:brcm96766 = " \
    -DCHIP_6766\
    -DCONFIG_BCM96766\
"

CFLAGS:append:brcm96813 = " \
    -DCHIP_6813 \
    -DCONFIG_BCM96813 \
    -DSUPPORT_DDR_SELF_REFRESH_PWRSAVE \
"

python do_patch:append() {

    import os, glob
    s_dir = d.getVar('S')
    workdir = d.getVar('WORKDIR')
    bb.plain(f"Brcm's hal patch:append with S as {s_dir}")
    bcm_ethsw_hal_path = os.path.join(workdir, 'bcm_ethsw_hal')

    if os.path.isfile(os.path.join(bcm_ethsw_hal_path, 'ethsw_hal.c')):
        os.system(f"rm -f {s_dir}/ethsw_hal.c")
        os.system(f"cp -av {bcm_ethsw_hal_path}/ethsw_hal.c {s_dir}/")
        os.system(f"cp -av {bcm_ethsw_hal_path}/ethsw_thread.c {s_dir}/")
        os.system(f"cp -av {bcm_ethsw_hal_path}/ethsw_private.h {s_dir}/")
        os.system(f"rm -f {s_dir}/ccsp_hal_ethsw.c")
        os.system(f"cp {bcm_ethsw_hal_path}/ethsw_hal.c {s_dir}/ccsp_hal_ethsw.c")
    else:
        shipped = glob.glob(os.path.join(bcm_ethsw_hal_path, '*.shipped'))
        if shipped:
            bb.plain(f"Consumer SDK: installing .shipped binary {shipped[0]}")
            os.system(f"cp {shipped[0]} {s_dir}/libhal_ethsw.so")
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
        install -m 0755 ${S}/libhal_ethsw.so ${D}${libdir}/libhal_ethsw.so.0.0.0
        ln -sf libhal_ethsw.so.0.0.0 ${D}${libdir}/libhal_ethsw.so.0
        ln -sf libhal_ethsw.so.0.0.0 ${D}${libdir}/libhal_ethsw.so
        
        # The pre-compiled Broadcom .shipped binary has an internal SONAME of
        # libbcm_ethsw_hal.so. We must provide a symlink matching the SONAME
        # so the runtime dynamic linker can successfully load it for components 
        # that linked against the HAL.
        ln -sf libhal_ethsw.so.0.0.0 ${D}${libdir}/libbcm_ethsw_hal.so
        exit 0
    fi
}

