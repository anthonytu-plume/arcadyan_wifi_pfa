SUMMARY = "Cthulhu capabilities plugin for per-container Linux capability management"
HOMEPAGE = "https://gitlab.com/prpl-foundation/lcm/plugins/cthulhu/cthulhu-capabilities"
LICENSE = "BSD-2-Clause-Patent"
LIC_FILES_CHKSUM = "file://LICENSE;md5=f8eaa5ae328592b1346db42ce2936d90"

SRC_URI = "https://gitlab.com/prpl-foundation/lcm/plugins/cthulhu/cthulhu-capabilities/-/archive/${PV}/cthulhu-capabilities-${PV}.tar.gz \
           file://0001-rdkb-users-root-and-role-path.patch"
SRC_URI[sha256sum] = "036ec871f721f88109ab12d089396a0b761253c1a382e14ab930249611f9397a"

S = "${WORKDIR}/cthulhu-capabilities-${PV}"

DEPENDS = "libamxc libamxm libamxp libamxd libamxo libamxb libsahtrace libcthulhu liblcm"

inherit pkgconfig

do_install() {
    oe_runmake install DEST=${D} STAGINGDIR=${STAGING_DIR_TARGET} \
        PKG_CONFIG_LIBDIR=${STAGING_DIR_TARGET}${libdir}/pkgconfig \
        CONFIGDIR=${STAGING_DIR_TARGET} \
        LIBDIR=${libdir} \
        INSTALL_LIB_DIR=${libdir} \
        INSTALL_BIN_DIR=${bindir} \
        RAW_VERSION=${PV}
}

FILES:${PN} += " \
    ${libdir}/amx/cthulhu/plugins/*.so \
    ${sysconfdir}/amx/cthulhu/extensions/ \
"
