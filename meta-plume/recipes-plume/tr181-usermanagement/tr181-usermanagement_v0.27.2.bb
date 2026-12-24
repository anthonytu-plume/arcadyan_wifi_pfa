SUMMARY = "TR-181 User Management plugin with RequiredCapabilities support"
HOMEPAGE = "https://gitlab.com/prpl-foundation/components/core/plugins/tr181-usermanagement"
LICENSE = "BSD-2-Clause-Patent"
LIC_FILES_CHKSUM = "file://LICENSE;md5=f8eaa5ae328592b1346db42ce2936d90"

SRC_URI = "https://gitlab.com/prpl-foundation/components/core/plugins/tr181-usermanagement/-/archive/${PV}/tr181-usermanagement-${PV}.tar.gz \
           file://0001-rdkb-expose-users-role-under-device-root.patch \
           file://tr181-usermanagement.service"
SRC_URI[sha256sum] = "2eea461115fe21663afaadf6fe07c1ea9e1eaeffe79fcf2c78e790a8d93c9b6f"

S = "${WORKDIR}/tr181-usermanagement-${PV}"

DEPENDS = "libamxc libamxd libamxo libamxb libsahtrace libamxj yajl libxcrypt"
RDEPENDS:${PN} = "mod-dmext"

inherit pkgconfig systemd

SYSTEMD_SERVICE:${PN} = "tr181-usermanagement.service"
SYSTEMD_AUTO_ENABLE:${PN} = "enable"

do_install() {
    oe_runmake install DEST=${D} STAGINGDIR=${STAGING_DIR_TARGET} \
        PKG_CONFIG_LIBDIR=${STAGING_DIR_TARGET}${libdir}/pkgconfig \
        CONFIGDIR=${STAGING_DIR_TARGET} \
        LIBDIR=${libdir} \
        INSTALL_LIB_DIR=${libdir} \
        INSTALL_BIN_DIR=${bindir} \
        RAW_VERSION=${PV}

    install -D -m 0644 ${WORKDIR}/tr181-usermanagement.service ${D}${systemd_unitdir}/system/tr181-usermanagement.service
}

FILES:${PN} += " \
    ${libdir}/amx/tr181-usermanagement/*.so \
    ${sysconfdir}/amx/tr181-usermanagement/ \
    ${sysconfdir}/init.d/ \
    ${bindir}/tr181-usermanagement \
    ${datadir}/acl.d/ \
    ${systemd_unitdir}/system/tr181-usermanagement.service \
"
