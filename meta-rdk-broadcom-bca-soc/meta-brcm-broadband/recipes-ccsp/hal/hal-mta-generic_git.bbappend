require hal_brcm_com.inc

# package_qa: Same rationale as hal-ethsw-generic / hal-platform-generic: this HAL ships
# Broadcom libmta_hal.so (built from source or installed from .shipped in consumer). We
# force shared libs into ${PN} via FILES_SOLIBSDEV="" below, which triggers "dev-so"
# (unversioned .so in non-dev package) and often "ldflags" (link flags differ from OE
# defaults). Apply the skip for all builds: full-source and consumer use the same
# packaging, so the same QA noise appears in both—not only when BCASDK_CONSUMER is set.
# already-stripped: in consumer mode we install pre-built .shipped binaries (libhal_mta.so and
# libbcm_voice_hal.so) that are already stripped; the QA strip check would otherwise fail.
INSANE_SKIP:${PN} += "ldflags dev-so already-stripped"

# By default, Yocto's packaging rules put unversioned *.so files into the
# ${PN}-dev package, meaning the libmta_hal.so symlink (used by components
# that linked against the SDK-internal SONAME) gets left out of the final
# rootfs. Clearing FILES_SOLIBSDEV and pulling *.so back into ${PN} fixes that.
FILES_SOLIBSDEV = ""
FILES:${PN} += "${libdir}/*.so"

FILESEXTRAPATHS:prepend := "${THISDIR}/hal-mta-generic:${BCASDK_ROOT}/userspace/private/libs:"

# In all modes, fetch the mta_hal directory from the BCASDK (it contains source
# in the full SDK, and the libmta_hal.so_<arch>.shipped pre-built binary in the
# consumer SDK) plus voice_dhcp_hal.h (non-proprietary header in this layer).
# Makefile.am.patch is only needed in full SDK mode where we recompile from
# source; consumer mode installs the .shipped binary and skips compile entirely.
#
# libmta_hal.so hard-NEEDs libbcm_voice_hal.so, libmdm_cbk_voice.so and libcms_dal.so.
# Split of ownership (each shlib must have exactly ONE provider, else do_package fails
# with "Multiple shlib providers"):
#   - libmdm_cbk_voice.so + libcms_dal.so : owned by bcm-userspace (it packages them into
#     the consumer rootfs).  This recipe must NOT ship them.
#   - libbcm_voice_hal.so : owned by NO other consumer recipe (bcm-userspace's SDK make
#     skips it -- its Bcmbuild.mk conditional_build gates on BRCM_VOICE_SUPPORT, off in the
#     voice-less base profile 968375GO).  So we fetch + ship it here, from the
#     libbcm_voice_hal.so_<arch>.shipped that bcm-consumer injects into the consumer SDK.
SRC_URI += " \
    file://mta_hal; \
    file://voice_dhcp_hal.h; \
    ${@'file://Makefile.am.patch;' if not d.getVar('BCASDK_CONSUMER') else ''} \
    ${@'file://bcm_voice_hal;' if d.getVar('BCASDK_CONSUMER') else ''} \
"

CFLAGS:append = " \
    ${@'-DDMP_VOICE_SERVICE_2' if not d.getVar('BCASDK_CONSUMER') else ''} \
"

TARGET_LDFLAGS += " \
    ${@'-lmdm_cbk_voice' if not d.getVar('BCASDK_CONSUMER') else ''} \
    ${@'-lcms_dal' if not d.getVar('BCASDK_CONSUMER') else ''} \
    ${@'-lbcm_voice_hal' if not d.getVar('BCASDK_CONSUMER') else ''} \
"

TARGET_LDFLAGS:append:brcm963xxx = " \
    -lxdslctl \
"

python do_patch:append() {
    import os, glob
    s_dir = d.getVar('S')
    workdir = d.getVar('WORKDIR')
    bcm_mta_hal_path = os.path.join(workdir, 'mta_hal')
    bb.plain(f"Brcm's hal patch:append with S as {s_dir}")

    # Gate on BCASDK_CONSUMER, NOT on the presence of mta_hal.c in the fetched dir.
    # The `file://mta_hal` fetcher copies without cleaning the destination, so a stale
    # Broadcom mta_hal.c from a prior full-source unpack can linger in ${WORKDIR}/mta_hal
    # alongside the consumer .shipped.  Inferring "full source" from that stale file would
    # wrongly compile proprietary source (needs bcm_comp_md.h, absent in the consumer
    # sysroot).  BCASDK_CONSUMER is the authoritative signal.
    if d.getVar('BCASDK_CONSUMER') != '1':
        # Full SDK (full-source build / create-consumer): compile Broadcom proprietary source.
        os.system(f"rm -f {s_dir}/mta_hal.c")
        os.system(f"cp -a {bcm_mta_hal_path}/mta_hal.c {s_dir}/")
        os.system(f"cp -a {bcm_mta_hal_path}/voice_dhcp_hal.c {s_dir}/")
        os.system(f"cp -a {workdir}/voice_dhcp_hal.h {s_dir}/")
    else:
        # Consumer SDK: use the .shipped pre-built binary produced by
        # do_consumer_release's voice-forced build step.  The .shipped is named
        # libmta_hal.so_<arch>.shipped (matching the BCASDK-internal library
        # name); we copy it as libhal_mta.so (the Yocto-side library name) and
        # drop a sentinel so do_compile/do_install short-circuit.
        shipped = glob.glob(os.path.join(bcm_mta_hal_path, '*.shipped'))
        if shipped:
            bb.plain(f"Consumer SDK: installing .shipped binary {shipped[0]}")
            os.system(f"cp {shipped[0]} {s_dir}/libhal_mta.so")
            with open(os.path.join(s_dir, '.shipped_consumer'), 'w') as f:
                f.write(shipped[0])
        else:
            # No .shipped means create-consumer's bcm-consumer do_configure:append did not
            # inject a real libmta_hal.so_<arch>.shipped (built from full source by
            # hal-mta-generic).  This consumer target is voice-enabled, so fail loudly rather
            # than ship a no-op HAL -- a silent stub would leave voice provisioning dead
            # (ccsp-mta-agent's voice_hal_register_cb / voice_hal_interface_info_notify bridge).
            bb.fatal("Consumer SDK: no libmta_hal.so_*.shipped in "
                     f"{bcm_mta_hal_path}. Re-run create-consumer with the MTA HAL injection "
                     "(bcm-consumer DEPENDS hal-mta-generic + do_configure:append).")
        # voice_dhcp_hal.h is shipped from this layer (non-proprietary); copy it
        # into ${S} so do_install:append below can stage it for downstream use.
        os.system(f"cp -a {workdir}/voice_dhcp_hal.h {s_dir}/")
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
        install -m 0755 ${S}/libhal_mta.so ${D}${libdir}/libhal_mta.so.0.0.0
        ln -sf libhal_mta.so.0.0.0 ${D}${libdir}/libhal_mta.so.0
        ln -sf libhal_mta.so.0.0.0 ${D}${libdir}/libhal_mta.so

        # The pre-compiled Broadcom .shipped binary has an internal SONAME of
        # libmta_hal.so (the BCASDK-internal name).  Provide a symlink so that
        # the runtime dynamic linker can resolve it for components linked
        # against the original SDK name.
        ln -sf libhal_mta.so.0.0.0 ${D}${libdir}/libmta_hal.so

        # Ship libbcm_voice_hal.so (a hard DT_NEEDED of libhal_mta.so that no other consumer
        # recipe provides -- bcm-userspace's SDK make skips it in the voice-less base profile).
        # libmdm_cbk_voice.so and libcms_dal.so are deliberately NOT installed here: bcm-userspace
        # owns them, and double-installing would cause a fatal "Multiple shlib providers" QA error.
        # Shell-only variables use the $var form (no braces) so BitBake does not expand them.
        for dep in bcm_voice_hal; do
            dep_shipped=$(ls ${WORKDIR}/$dep/*.shipped 2>/dev/null | head -1)
            if [ -n "$dep_shipped" ]; then
                # Strip _<arch>.shipped to get the canonical SDK lib name (libbcm_voice_hal.so).
                base=$(basename "$dep_shipped")
                soname=${base%_*.shipped}
                install -m 0755 "$dep_shipped" ${D}${libdir}/$soname.0.0.0
                ln -sf $soname.0.0.0 ${D}${libdir}/$soname.0
                ln -sf $soname.0.0.0 ${D}${libdir}/$soname
                bbnote "Installed $dep .shipped binary as $soname"
            else
                bbfatal "Consumer SDK: $dep/*.shipped not found; libhal_mta.so hard-NEEDs lib$dep.so. create-consumer must inject it (bcm-consumer do_configure:append)."
            fi
        done

        # Stage voice_dhcp_hal.h so downstream voice managers can include it.
        install -d ${D}/usr/include/ccsp
        install -m 0644 ${S}/voice_dhcp_hal.h ${D}/usr/include/ccsp

        # Exit early to prevent the default autotools do_install from running,
        # which would attempt `make install` and fail since we skipped compile.
        exit 0
    fi
}

do_install:append() {
    # Full-source only: stage voice_dhcp_hal.h for downstream components.  In consumer mode
    # do_install:prepend installs the .shipped and stages the header, then exits early, so
    # this append never runs (there is no consumer branch here by design -- a consumer build
    # without a .shipped is now fatal in do_patch, never a stub).
    if [ "${BCASDK_CONSUMER}" != "1" ]; then
        echo "Install voice_dhcp_hal.h for other components."
        install -d ${D}/usr/include/ccsp
        install -m 0644 ../voice_dhcp_hal.h ${D}/usr/include/ccsp
    fi
}
