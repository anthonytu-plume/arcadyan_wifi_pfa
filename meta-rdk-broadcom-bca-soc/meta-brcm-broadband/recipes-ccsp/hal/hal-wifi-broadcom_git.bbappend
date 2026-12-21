# Consumer SDK: WiFi HAL proprietary libraries (libwldm, libwldpd, libshared, libwlcsm)
# are absent from the consumer SDK sysroot.  Use the .shipped pre-built binary
# produced by the full-SDK hal-wifi-broadcom Yocto build and copied to
# bcasdk.cons/ by runme.sh create-consumer.
#
# The .shipped binary is libhal_wifi.so_aarch64.shipped placed in:
#   bcasdk.cons/userspace/private/apps/wlan/rdk/hal-wifi-broadcom/
# runme.sh build the hal-wifi-broadcom recipe with the full SDK before running
# bcm-consumer, then copies libhal_wifi.so.0.0.0 into bcasdk.cons/ after
# extracting the consumer tarball.

# Consumer SDK: skip QA checks for the pre-built .shipped binary:
#   ldflags       - binary was linked against full-SDK libs absent from consumer sysroot
#   already-stripped - .shipped binary has no debug symbols (extracted from sstate package layer)
#   file-rdeps    - libhal_wifi.so depends on libwldm/libwldpd/libshared/libwlcsm (proprietary
#                   WiFi libs installed by bcm-userspace at runtime, no Yocto recipe provider)
INSANE_SKIP:${PN} += "${@'ldflags already-stripped file-rdeps' if d.getVar('BCASDK_CONSUMER') else ''}"

# Consumer SDK only: add bcasdk.cons/wlan/rdk/ to file search path so
# file://hal-wifi-broadcom can find the .shipped binary directory.
# Conditional to avoid changing the recipe hash in non-consumer (full) builds.
FILESEXTRAPATHS:prepend = "${@'%s/userspace/private/apps/wlan/rdk:' % d.getVar('BCASDK_ROOT') if d.getVar('BCASDK_CONSUMER') else ''}"

# Consumer SDK: add the .shipped binary directory; source tree and patches are guarded
# in the meta-wifi bbappend via SRC_URI:remove.
SRC_URI:append = " ${@'file://hal-wifi-broadcom;' if d.getVar('BCASDK_CONSUMER') else ''}"

# LIC_FILES_CHKSUM fix for consumer mode (BCASDK_CONSUMER) is now handled directly in
# hal-wifi-broadcom_git.bb (in bcasdk/meta-wifi) via anonymous python -- no duplicate needed here.

python do_patch:append() {
    import os, glob
    if not d.getVar('BCASDK_CONSUMER'):
        return
    # Consumer SDK: detect .shipped binary matching TARGET_ARCH and mark for skip.
    # Select by arch suffix (e.g. libhal_wifi.so_aarch64.shipped for aarch64,
    # libhal_wifi.so_arm.shipped or libhal_wifi.so_armhfp.shipped for ARM).
    # Fall back to any .shipped file if no arch-specific one is found.
    s_dir = d.getVar('S')
    workdir = d.getVar('WORKDIR')
    hal_dir = os.path.join(workdir, 'hal-wifi-broadcom')
    target_arch = d.getVar('TARGET_ARCH') or ''
    all_shipped = glob.glob(os.path.join(hal_dir, '*.shipped'))
    # Prefer exact TARGET_ARCH match, then any match containing target_arch prefix
    arch_match = [f for f in all_shipped if os.path.basename(f).startswith(f'libhal_wifi.so_{target_arch}')]
    chosen = arch_match[0] if arch_match else (all_shipped[0] if all_shipped else None)
    if chosen:
        bb.plain(f"Consumer SDK: using WiFi HAL .shipped binary {chosen} (TARGET_ARCH={target_arch})")
        # ${S} (${WORKDIR}/wifi/source/wifi) is normally created by unpacking
        # file://wifi, which is removed in consumer builds.  Create it explicitly.
        os.makedirs(s_dir, exist_ok=True)
        os.system(f"cp {chosen} {s_dir}/libhal_wifi.so")
        with open(os.path.join(s_dir, '.shipped_consumer'), 'w') as f:
            f.write(chosen)
    else:
        bb.warn("Consumer SDK: WiFi HAL .shipped binary not found in " + hal_dir +
                "; source compilation will be attempted and may fail")
}

do_configure:prepend() {
    # Consumer SDK: skip autotools configure when using .shipped binary;
    # configure would fail because WiFi libraries (libwldm etc.) are absent
    # from the consumer SDK sysroot.
    if [ -f "${S}/.shipped_consumer" ]; then
        bbnote "Consumer SDK: skipping WiFi HAL configure, using .shipped binary"
        exit 0
    fi
}

do_compile:prepend() {
    # Consumer SDK: skip compilation when .shipped binary is present
    if [ -f "${S}/.shipped_consumer" ]; then
        bbnote "Consumer SDK: skipping WiFi HAL compilation, using .shipped binary"
        exit 0
    fi
}

do_install:prepend() {
    # Consumer SDK: install the .shipped binary directly instead of autotools output
    if [ -f "${S}/.shipped_consumer" ]; then
        install -d ${D}${libdir}
        install -m 0755 ${S}/libhal_wifi.so ${D}${libdir}/libhal_wifi.so.0.0.0
        ln -sf libhal_wifi.so.0.0.0 ${D}${libdir}/libhal_wifi.so.0
        ln -sf libhal_wifi.so.0.0.0 ${D}${libdir}/libhal_wifi.so
        exit 0
    fi
}

# Consumer SDK PRODUCE side: nothing to do here.  When this recipe is built from
# full source (create-consumer, BCASDK_CONSUMER unset) it publishes
# libhal_wifi.so.0.0.0 to its sysroot as usual; bcm-consumer DEPENDS on this recipe
# and injects that prebuilt into its own tarball staging tree (see bcm-consumer.bb
# do_configure:append).  No write into the bcasdk source tree.
