FILESEXTRAPATHS:prepend := "${THISDIR}/${PN}:"
SRC_URI:append = " \
    file://0001-brcm-to-specify-base-interface-for-ppp.patch \
    file://0002-brcm-to-fix-crash-use-null-pointer.patch \
    file://0003-brcm-to-specify-ppp-version.patch \
    file://0004-brcm-to-fix-unused-variable-error.patch \
"
CFLAGS:append = " -DUSE_PPP_DAEMON "
CFLAGS:append:kirkstone = " ${@bb.utils.contains('DISTRO_FEATURES', 'safec', ' -fPIC -I${STAGING_INCDIR}/safeclib', '-fPIC', d)}"
