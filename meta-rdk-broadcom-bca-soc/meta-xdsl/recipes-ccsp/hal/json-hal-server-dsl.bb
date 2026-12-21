# ============================================================================
# Copyright (c) 2021 Broadcom. All rights reserved.
# ============================================================================
#
SUMMARY = "This receipe provides JSON HAL Server DSL."
LICENSE = "CLOSED"

require recipes-ccsp/hal/hal_brcm_com.inc
DEPENDS += "json-hal-server-glue json-hal-lib"

FILESEXTRAPATHS:prepend := "${BCASDK_ROOT}/packages/dsl/RDK:"
SRC_URI = "file://json_hal_server_dsl;"
SRC_URI += "file://autoconf;"

S = "${WORKDIR}/json_hal_server_dsl"
SRCREV_FORMAT = "json_hal_server_dsl"

inherit autotools

CFLAGS += "-ljson_hal_server"

# Consumer SDK: do_consumer_release deletes json_hal_server_dsl.c and saves a
# .shipped binary (json_hal_server_dsl_<arch>.shipped) instead.  Detect the
# .shipped file at unpack time and skip compilation, mirroring the pattern used
# by json-hal-server-glue.bb and other HAL recipes.
python do_unpack:append() {
    import os, glob, shutil
    src_path = d.getVar('WORKDIR', True)+'/autoconf/'
    dest_path = d.getVar('S', True)

    shipped = glob.glob(os.path.join(dest_path, '*.shipped'))
    if shipped:
        bb.plain(f"Consumer SDK: installing .shipped binary {shipped[0]}")
        os.system(f"cp {shipped[0]} {dest_path}/json_hal_server_dsl")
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

do_install:prepend() {
    if [ -f "${S}/.shipped_consumer" ]; then
        install -d ${D}${bindir}
        install -m 0755 ${S}/json_hal_server_dsl ${D}${bindir}/json_hal_server_dsl
        exit 0
    fi
}

# Skip QA checks for pre-built .shipped binary (no debug symbols, unresolved shlib refs).
INSANE_SKIP:${PN} += "${@'ldflags already-stripped file-rdeps' if d.getVar('BCASDK_CONSUMER') else ''}"
