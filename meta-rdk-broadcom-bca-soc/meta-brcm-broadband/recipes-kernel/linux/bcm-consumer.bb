DESCRIPTION = "BCA consumer - monolithic build of bcasdk"
LICENSE = "CLOSED"

inherit brcm_utilities

DEPENDS += "gcc-runtime openssl-native bison-native zlib util-linux-libuuid cjson"
DEPENDS += "pkgconfig-native util-linux-libuuid-native"
PKG_CONFIG_PATH_ADD="${PKG_CONFIG_PATH}:/usr/lib/x86_64-linux-gnu/pkgconfig"
DEPENDS += "json-c jansson libnl libxcrypt openssl curl lzo dtc libxml2 libpcre2"
DEPENDS += "json-hal-lib nghttp2"

DEPENDS += " ${@bb.utils.contains('BUILD_BCM_BSTORM', 'y', 'cmake-native', '', d)}"

# Consumer SDK: pull the WiFi HAL from hal-wifi-broadcom's sysroot so do_configure:append
# below can inject its libhal_wifi.so.0.0.0 into the tarball staging tree (${S}) as the
# .shipped prebuilt -- without ever writing into the bcasdk source tree.  hal-wifi-broadcom
# builds from full source here (BCASDK_CONSUMER unset in create-consumer).
DEPENDS += "hal-wifi-broadcom"

# Consumer SDK (voice profiles only): build the MTA/voice HAL from full source so
# do_configure:append can inject its libhal_mta.so.0.0.0 into the tarball staging tree as
# the libmta_hal.so_<arch>.shipped prebuilt.  hal-mta-generic builds from full source here
# (BCASDK_CONSUMER unset during create-consumer), so its real voice_dhcp_hal.c -- which
# implements voice_hal_register_cb / voice_hal_interface_info_notify -- is compiled in.
# ccsp-mta-agent calls those symbols; without the .shipped the consumer SDK ships no MTA HAL
# and build-consumer falls back to no-op stubs (dead voice provisioning).  Guarded on
# BRCM_VOICE_ENABLE so voice-disabled consumer profiles skip the (unlinkable) voice build.
DEPENDS += "${@bb.utils.contains('BRCM_VOICE_ENABLE', 'y', 'hal-mta-generic', '', d)}"

# Consumer SDK: ensure bcm-userspace's do_deploy runs before do_configure so the WiFi runtime
# artifacts (config files, scripts) are available in ${DEPLOY_DIR}/wifi-consumer/ for injection.
do_configure[depends] += "bcm-userspace:do_deploy"


FILESEXTRAPATHS:prepend := "${RDK_ROOT_PATH}/${BCASDK_DIR}:"
S = "${WORKDIR}/bcm963xx"
SRC_URI += "file://./;subdir=bcm963xx"

# patches from bcm-userspace
SRC_URI += "${@bb.utils.contains('BRCM_PKTCBL_ENABLE', 'y', 'file://0001-dpoe-pktcbl-build-issue.patch', ''  , d)}"
# 0002-c-ares patch not needed in RDK: we build with GCC; -Werror=partial-availability is Apple Clang-only

do_install[noexec] = "1"
do_package[noexec] = "1"
do_package_qa[noexec] = "1"
do_packagedata[noexec] = "1"
do_package_write_ipk[noexec] = "1"
do_package_write_rpm[noexec] = "1"
do_package_write_deb[noexec] = "1"
do_populate_sysroot[noexec] = "1"

# do_install and packaging are disabled; the only output is the consumer
# SDK tarball produced by do_consumer_release during do_compile.

do_configure[postfuncs] = ""

do_configure:prepend:aarch64 () {
    [[ -L  ${WORKDIR}/recipe-sysroot/bin ]] || \
       ln -s ${WORKDIR}/recipe-sysroot-native/usr/bin/aarch64-rdk-linux  ${WORKDIR}/recipe-sysroot/bin

    # libcreduction searches TOOLCHAIN_TOP/TOOLCHAIN_PREFIX (recipe-sysroot/aarch64-rdk-linux)
    # for toolchain libs.  In an OE sysroot the libs live directly in lib/ and usr/lib/ so we
    # create a bridge directory with symlinks so that `find -L` discovers them.
    if [ ! -d ${WORKDIR}/recipe-sysroot/aarch64-rdk-linux ]; then
        mkdir -p ${WORKDIR}/recipe-sysroot/aarch64-rdk-linux
        ln -s ${WORKDIR}/recipe-sysroot/lib     ${WORKDIR}/recipe-sysroot/aarch64-rdk-linux/lib
        ln -s ${WORKDIR}/recipe-sysroot/usr/lib  ${WORKDIR}/recipe-sysroot/aarch64-rdk-linux/usr-lib
    fi
}

do_configure:prepend:armv7a () {
    [[ -L  ${WORKDIR}/recipe-sysroot/bin ]] || \
       ln -s ${WORKDIR}/recipe-sysroot-native/usr/bin/arm-rdk-linux-gnueabi  ${WORKDIR}/recipe-sysroot/bin

    # libcreduction searches TOOLCHAIN_TOP/TOOLCHAIN_PREFIX (recipe-sysroot/arm-rdk-linux-gnueabi)
    # for toolchain libs.  In an OE sysroot the libs live directly in lib/ and usr/lib/ so we
    # create a bridge directory with symlinks so that `find -L` discovers them.
    if [ ! -d ${WORKDIR}/recipe-sysroot/arm-rdk-linux-gnueabi ]; then
        mkdir -p ${WORKDIR}/recipe-sysroot/arm-rdk-linux-gnueabi
        ln -s ${WORKDIR}/recipe-sysroot/lib     ${WORKDIR}/recipe-sysroot/arm-rdk-linux-gnueabi/lib
        ln -s ${WORKDIR}/recipe-sysroot/usr/lib  ${WORKDIR}/recipe-sysroot/arm-rdk-linux-gnueabi/usr-lib
    fi

    # The 963178 profile includes a few aarch64 prebuilt binaries (locpold, afcmd) in
    # fs.install/.  libcreduction detects them and runs a 64-bit pass that searches
    # recipe-sysroot/aarch64-rdk-linux/ for toolchain libs.  The ARM recipe-sysroot has
    # no aarch64 libs so we create an empty directory.  libcreduction's find commands
    # won't error out on a missing path, and all missing 64-bit libs are suppressed as
    # warnings (not fatal errors) because CONSUMER_BUILD is set via filesystem.tgz.
    mkdir -p ${WORKDIR}/recipe-sysroot/aarch64-rdk-linux
}

do_configure () {
    echo ${WORKDIR}

    chmod u+w targets/arch/RDK.arch
    sed -i "s|^\+BRCM_ALT_ARM_TOOLCHAIN_TOPDIR=.*$|\+BRCM_ALT_ARM_TOOLCHAIN_TOPDIR=recipe-sysroot|" \
        targets/arch/RDK.arch
    sed -i "s|^\+BRCM_ALT_AARCH64_TOOLCHAIN_TOPDIR=.*$|\+BRCM_ALT_AARCH64_TOOLCHAIN_TOPDIR=recipe-sysroot|" \
        targets/arch/RDK.arch

    sed -i "s|^.*BRCM_ALT_TOOLCHAIN_BASE||" targets/config.in

    if [ "${BRCM_VOICE_ENABLE}" = "y" ]; then
        [[ -L ${S}/userspace/private/apps/voice/inc/openssl ]] || \
            ln -s ${WORKDIR}/recipe-sysroot/usr/include/openssl \
            ${S}/userspace/private/apps/voice/inc/openssl
    fi

    [[ -L ${WORKDIR}/recipe-sysroot/usr/include/netlink ]] || \
      ln -s ${WORKDIR}/recipe-sysroot/usr/include/libnl3/netlink \
      ${WORKDIR}/recipe-sysroot/usr/include/netlink

    [[ -L ${WORKDIR}/recipe-sysroot/usr/include/libxml ]] || \
      ln -s ${WORKDIR}/recipe-sysroot/usr/include/libxml2/libxml \
      ${WORKDIR}/recipe-sysroot/usr/include/libxml

    # The SDK's WiFi binaries link against libcrypt.so.1 (old glibc libcrypt),
    # but OE provides libcrypt.so.2 from libxcrypt. libcreduction scans the
    # toolchain sysroot and fails if .so.1 is absent. Create a compat symlink
    # since libxcrypt .so.2 is ABI-compatible with .so.1 callers.
    [[ -L ${WORKDIR}/recipe-sysroot/usr/lib/libcrypt.so.1 ]] || \
      ln -s ${WORKDIR}/recipe-sysroot/usr/lib/libcrypt.so.2 \
      ${WORKDIR}/recipe-sysroot/usr/lib/libcrypt.so.1

    mkdir -p userspace/public/apps/obuspa/obuspa/src/vendor/

    # Remove autodetect files from excluded dirs so those subtrees are skipped.
    # Each .cfg: lines starting with // are exclusions (same format as bcm-userspace-srcuri.cfg).
    # bcm-userspace-srcuri.cfg: only //userspace/ lines apply. bcm-consumer-srcuri.cfg: all // lines apply.
    for SKIP_CFG in "${THISDIR}/bcm-userspace/bcm-userspace-srcuri.cfg" "${THISDIR}/bcm-consumer-srcuri.cfg"; do
        [ -f "$SKIP_CFG" ] || continue
        if [ "$SKIP_CFG" = "${THISDIR}/bcm-userspace/bcm-userspace-srcuri.cfg" ]; then
            PREFIX="//userspace/"
        else
            PREFIX="//"
        fi
        while IFS= read -r line; do
            line=$(echo "$line" | tr -d '[:space:]')
            [[ "$line" != ${PREFIX}* ]] && continue
            line="${line#//}"
            [ -z "$line" ] && continue
            if [ -d "${S}/${line}" ]; then
                find "${S}/${line}" -name autodetect -delete
            fi
        done < "$SKIP_CFG"
    done

}

# Consumer SDK: inject WiFi artifacts into the tarball staging tree (${S} = WORKDIR copy of
# bcasdk).  Two things are injected before do_compile's do_consumer_release packs them:
#  1. libhal_wifi.so.0.0.0 from hal-wifi-broadcom's recipe-sysroot → hal-wifi-broadcom/.shipped
#  2. WiFi runtime files (config, scripts, CONSUMER_FILES) from bcm-userspace's do_deploy
#     → userspace/private/apps/wlan/rdk/consumer/ (= WIFI_CONSUMER_DIR relative path)
# bcasdk source tree is never written to.
do_configure:append() {
    install -d ${S}/userspace/private/apps/wlan/rdk/hal-wifi-broadcom
    install -m 0644 ${RECIPE_SYSROOT}${libdir}/libhal_wifi.so.0.0.0 \
        ${S}/userspace/private/apps/wlan/rdk/hal-wifi-broadcom/libhal_wifi.so_${TARGET_ARCH}.shipped
    bbplain "Consumer SDK: injected WiFi HAL prebuilt -> ${S}/userspace/private/apps/wlan/rdk/hal-wifi-broadcom/libhal_wifi.so_${TARGET_ARCH}.shipped"

    # Inject WiFi runtime files from bcm-userspace deploy into the consumer/ staging subdir.
    # After tarball extraction, bcasdk.cons/userspace/private/apps/wlan/rdk/consumer/ is the
    # WIFI_CONSUMER_DIR that build-consumer's bcm-userspace reads config/scripts from.
    WIFI_CONSUMER_DEPLOY="${DEPLOY_DIR}/wifi-consumer"
    if [ -d "${WIFI_CONSUMER_DEPLOY}" ]; then
        WIFI_CONS_DEST="${S}/userspace/private/apps/wlan/rdk/consumer"
        install -d "${WIFI_CONS_DEST}"
        cp -rf "${WIFI_CONSUMER_DEPLOY}/." "${WIFI_CONS_DEST}/"
        bbplain "Consumer SDK: injected WiFi consumer dir -> ${WIFI_CONS_DEST}"
    else
        bbwarn "Consumer SDK: ${WIFI_CONSUMER_DEPLOY} absent; WiFi runtime files will be missing from bcasdk.cons"
    fi

    # Inject the MTA/voice HAL prebuilts into the tarball staging tree as .shipped binaries.
    # After extraction they land in bcasdk.cons/userspace/private/libs/, where build-consumer's
    # hal-mta-generic bbappend finds them (glob *.shipped) and installs them instead of
    # stub-building.  The SDK's native make never builds these in the consumer-release context
    # (their voice deps come from Yocto recipes, not the SDK make), so this injection is the
    # only path that produces a real MTA HAL for the consumer SDK.  Two libs are injected:
    #   1. libmta_hal.so_<arch>.shipped  -- the MTA HAL (built by hal-mta-generic from full src).
    #   2. libbcm_voice_hal.so_<arch>.shipped -- a hard DT_NEEDED of libmta_hal.so that NO other
    #      consumer recipe provides (bcm-userspace ships libmdm_cbk_voice.so / libcms_dal.so but
    #      not libbcm_voice_hal.so).  Pulled from bcm-userspace's full-source sysroot (/lib).
    # Voice-disabled profiles skip this block (hal-mta-generic not in DEPENDS) and fall back to
    # stubs.  Missing prebuilts are fatal (not silent) so a broken consumer SDK never ships.
    if [ "${BRCM_VOICE_ENABLE}" = "y" ]; then
        MTA_HAL_PREBUILT="${RECIPE_SYSROOT}${libdir}/libhal_mta.so.0.0.0"
        if [ -f "${MTA_HAL_PREBUILT}" ]; then
            install -d ${S}/userspace/private/libs/mta_hal
            install -m 0644 "${MTA_HAL_PREBUILT}" \
                ${S}/userspace/private/libs/mta_hal/libmta_hal.so_${TARGET_ARCH}.shipped
            bbplain "Consumer SDK: injected MTA HAL prebuilt -> ${S}/userspace/private/libs/mta_hal/libmta_hal.so_${TARGET_ARCH}.shipped"
        else
            bbfatal "Consumer SDK: BRCM_VOICE_ENABLE=y but ${MTA_HAL_PREBUILT} not found; hal-mta-generic full-source build must produce it. Without it the consumer SDK would ship a no-op MTA HAL."
        fi

        VOICE_HAL_PREBUILT="${RECIPE_SYSROOT}${base_libdir}/libbcm_voice_hal.so"
        if [ -f "${VOICE_HAL_PREBUILT}" ]; then
            install -d ${S}/userspace/private/libs/bcm_voice_hal
            install -m 0644 "${VOICE_HAL_PREBUILT}" \
                ${S}/userspace/private/libs/bcm_voice_hal/libbcm_voice_hal.so_${TARGET_ARCH}.shipped
            bbplain "Consumer SDK: injected voice HAL prebuilt -> ${S}/userspace/private/libs/bcm_voice_hal/libbcm_voice_hal.so_${TARGET_ARCH}.shipped"
        else
            bbfatal "Consumer SDK: BRCM_VOICE_ENABLE=y but ${VOICE_HAL_PREBUILT} not found; bcm-userspace full-source build must stage it. libmta_hal.so hard-NEEDs libbcm_voice_hal.so, which no consumer recipe otherwise provides."
        fi
    fi
}

# Match bcm-userspace.bb: bcasdk make.common applies RDK_BUILD_FLAGS (via CFLAGS) and
# RDK_LD_FLAGS when RDK_BUILD=y.  env -i below strips the environment, so without these the
# SDK build runs at -O0 and keeps dead crypto code in nvram_ext.o that references
# memcpy_s/memset_s/memcmp_ct, which fails to link in libnvram.so.
RDK_BUILD_FLAGS = "-Os"
RDK_BUILD_FLAGS:append = "${@bb.utils.contains('DISTRO_FEATURES', 'BAS', ' -DSUPPORT_BAS2', '', d)}"
RDK_LD_FLAGS = "${BRCM_PAGE_SIZE_LDFLAGS}"
do_compile () {
    # Restore rdk_hal_headers autodetect so regular_build installs RDK HAL API
    # headers (ccsp_hal_ethsw.h, platform_hal.h, fwupgrade_hal.h) into fs.build.
    # do_configure deletes it via bcm-userspace-srcuri.cfg exclusion since the
    # Yocto bcm-userspace recipe provides these headers from separate halif recipes.
    # For bcm-consumer, the native SDK make needs them to compile the RDK HAL packages.
    touch ${S}/userspace/public/libs/rdk_hal_headers/autodetect

    cd release
    chmod u+x do_consumer_release consumer_install

    # do_consumer_release copies rebuilt WiFi .o files into prebuilt/ dirs
    # but does not create them first; mkdir -p so the cp does not fail.
    sed -i '/# Replace prebuilt binaries with new built ones/a\    mkdir -p $impl_dir/main/src/wl/linux/prebuilt $impl_dir/main/src/dhd/linux/prebuilt $impl_dir/sys/src/dhd/linux/prebuilt $impl_dir/main/src/igs/linux/prebuilt $impl_dir/main/src/emf/linux/prebuilt $impl_dir/main/src/hnd/linux/prebuilt' do_consumer_release
    BRCM_SOC_PROFILE_PLUS=$(echo "${BRCM_SOC_PROFILE}" | tr '_' '+')
    ./maketargets ${BRCM_SOC_PROFILE_PLUS}

    # maketargets with '+' notation resolves the named profile (e.g. 968880GOV)
    # through targets/definitions/profiles to a base profile (e.g. 968880GO) and
    # patches that base in-place.  do_consumer_release must receive the resolved
    # base name so it finds targets/<base>/<base>.
    PROFILE_HEAD=$(echo "${BRCM_SOC_PROFILE_PLUS}" | cut -d'+' -f1)
    BASE_PROFILE=$(awk -F'[: ,]+' -v key="${PROFILE_HEAD}" \
        '$1 == key { print $2; exit }' ../targets/definitions/profiles)
    : ${BASE_PROFILE:=${PROFILE_HEAD}}

    # Note: libhal_wifi.so_aarch64.shipped is NOT built here.  maketargets only
    # applies kernel configuration (it is a Perl script that patches .config files);
    # it does NOT build userspace WiFi libraries (libwldm.so, libwldpd.so, etc.).
    # Those are built by the separate Yocto hal-wifi-broadcom recipe (DEPENDS above,
    # built from full source in create-consumer).  do_configure:append injected its
    # libhal_wifi.so.0.0.0 -- pulled from our recipe-sysroot -- into ${S} as
    #   ${S}/userspace/private/apps/wlan/rdk/hal-wifi-broadcom/libhal_wifi.so_<arch>.shipped
    # so do_consumer_release packs it into the consumer tarball; it lands in bcasdk.cons/
    # on extraction.  The bcasdk source tree is never written to.

    # env -i strips all environment variables; PKG_CONFIG_PATH and
    # PKG_CONFIG_SYSROOT_DIR must be passed through so that SDK components
    # (e.g. iw) can locate libnl and other sysroot libraries via pkg-config.
    # do_consumer_release's arg parser matches each token literally against its
    # options table (no getopts bundling), so combined short flags like -Fyv are
    # rejected as "Invalid parameter -Fyv". -v/-d/--debug takes a value (it's a
    # debug level compared numerically in dprint()), so passing it as a bare flag
    # swallows the next token (-p) as its value and drops the profile -- omit it
    # and just pass -F/-y/-p separately below.
    env -i \
    GCC6="${GCC6_COMPILER}" \
    BRCM_ALT_TOOLCHAIN_BASE=${WORKDIR} \
    PATH="/usr/bin:/bin:${PATH}" \
    RDKB_BCALINUX_SYSROOT=${WORKDIR}/recipe-sysroot \
    RDK_BUILD_FLAGS="${RDK_BUILD_FLAGS}" \
    RDK_LD_FLAGS="${RDK_LD_FLAGS}" \
    PKG_CONFIG_PATH="${WORKDIR}/recipe-sysroot/usr/lib/pkgconfig:${WORKDIR}/recipe-sysroot/usr/share/pkgconfig" \
    PKG_CONFIG_SYSROOT_DIR="${WORKDIR}/recipe-sysroot" \
    ./do_consumer_release -F -y -p ${BASE_PROFILE}


#   env -i \
#   GCC6="${GCC6_COMPILER}" \
#   BRCM_ALT_TOOLCHAIN_BASE=${WORKDIR} \
#   PATH=$PATH \
#  RDKB_BCALINUX_SYSROOT=${WORKDIR}/recipe-sysroot \
#    make -C ${S} \
#    BRCM_MAX_JOBS=${BRCM_MAX_JOBS}  V=1 \
#    PKG_CONFIG_PATH=${PKG_CONFIG_PATH_ADD} PROFILE=${BRCM_SOC_PROFILE} \
#    pbuildvar recipe_prebuild recipe_kernel hosttools recipe_userspace

}

