# ============================================================================
# Copyright (c) 2021 Broadcom. All rights reserved.
# ============================================================================
#
SUMMARY = "This receipe provides JSON HAL Server Glue."
LICENSE = "CLOSED"

require hal_brcm_com.inc
DEPENDS += "json-hal-lib"

FILESEXTRAPATHS:prepend := "${BCASDK_ROOT}/packages/common/RDK:"
SRC_URI = "file://json_hal_server_glue;"
SRC_URI += "file://autoconf;"

S = "${WORKDIR}/json_hal_server_glue"
SRCREV_FORMAT = "json_hal_server_glue"

inherit autotools

# package_qa: libjson_hal_server_glue.so follows the same HAL pattern (shared lib in ${PN}). Skip
# ldflags and dev-so for all builds; consumer-only was insufficient once full-source builds hit the
# same QA with identical packaging.
INSANE_SKIP:${PN} += "ldflags dev-so"
# Consumer tarball sometimes leaves stricter ldflags issues on the -dev split; keep skipping ldflags
# there only when using the sanitized SDK.
INSANE_SKIP:${PN}-dev += "${@'ldflags' if d.getVar('BCASDK_CONSUMER') else ''}"

python do_unpack:append() {
    import os, glob, shutil
    src_path = d.getVar('WORKDIR', True)+'/autoconf/'
    dest_path = d.getVar('S', True)

    shipped = glob.glob(os.path.join(dest_path, '*.shipped'))
    if shipped:
        bb.plain(f"Consumer SDK: installing .shipped binary {shipped[0]}")
        os.system(f"cp {shipped[0]} {dest_path}/libjson_hal_server_glue.so")
        with open(os.path.join(dest_path, '.shipped_consumer'), 'w') as f:
            f.write(shipped[0])
    else:
        for filename in os.listdir(src_path):
            shutil.copy(src_path+filename, dest_path)
        for f in ('Makefile', 'Bcmbuild.mk', 'Makefile.fullsrc'):
            p = os.path.join(dest_path, f)
            if os.path.exists(p):
                os.remove(p)
}

do_compile:prepend() {
    if [ -f "${S}/.shipped_consumer" ]; then
        bbnote "Consumer SDK: skipping compilation, using .shipped binary"
        exit 0
    fi
}

do_install() {
    if [ -f "${S}/.shipped_consumer" ]; then
        install -d ${D}${libdir}
        install -m 0755 ${S}/libjson_hal_server_glue.so ${D}${libdir}/libjson_hal_server_glue.so.0.0.0
        ln -sf libjson_hal_server_glue.so.0.0.0 ${D}${libdir}/libjson_hal_server_glue.so.0
        ln -sf libjson_hal_server_glue.so.0.0.0 ${D}${libdir}/libjson_hal_server_glue.so
        # json_hal_server_glue.h is deleted from consumer tarball by delete_source,
        # but dependents (json-hal-server-dsl) may need it if falling back to source
        # compilation.  Install it from the source dir if present.
        if [ -f "${S}/json_hal_server_glue.h" ]; then
            install -d ${D}${exec_prefix}/include
            install -m 0644 ${S}/json_hal_server_glue.h ${D}${exec_prefix}/include/
        fi
    else
        autotools_do_install
        install -d ${D}${exec_prefix}/include
        cp ${S}/json_hal_server_glue.h ${D}${exec_prefix}/include
    fi
}

# By default, Yocto's packaging rules put unversioned *.so files into the
# ${PN}-dev package, meaning custom symlinks get left out of the final
# rootfs. The following two lines prevent this by clearing FILES_SOLIBSDEV
# and moving all .so files back into the main ${PN} package.
FILES_SOLIBSDEV = ""
FILES:${PN} += "${libdir}/*.so*"

