SUMMARY = "Plume vendor plugin for obuspa"
DESCRIPTION = "Shared object plugin for obuspa (loaded with --plugin/-x) \
implementing the get_trust_store_cb vendor hook. Loads additional CA \
certificates listed in the TrustStoreURI and TrustStoreRestrictedURI \
environment variables into obuspa's trust store with the default and \
Untrusted roles respectively."
LICENSE = "CLOSED"

DEPENDS = "obuspa openssl"
RDEPENDS:${PN} += "obuspa"

SRC_URI = "file://usp_pa_vendor_plume.c"

S = "${WORKDIR}"

# Build configuration mirrors the existing obuspa plugin built by the usp-pa
# recipe (usp-pa-vendor-rdk, src/vendor/Makefile.am + configure.ac):
# - same obuspa header include dirs from the sysroot
# - ENABLE_UDS defined, needed to work with the default vendor_defs.h
#   (USP Broker and USP Service functionalities need the UDS MTP)
# - built as a plain shared module, installed into ${libexecdir}
# USP_* symbols are left undefined in the .so and resolve at dlopen() time
# from the obuspa binary, which is linked with -rdynamic.
do_compile () {
    ${CC} ${CPPFLAGS} ${CFLAGS} -Wall -Wfatal-errors -DENABLE_UDS -fPIC -shared \
        -I${STAGING_INCDIR}/obuspa \
        -I${STAGING_INCDIR}/obuspa/core \
        -I${STAGING_INCDIR}/obuspa/include \
        -o usp-pa-vendor-plume.so ${S}/usp_pa_vendor_plume.c \
        ${LDFLAGS} -lcrypto
}

do_install () {
    install -d ${D}${libexecdir}
    install -m 0755 usp-pa-vendor-plume.so ${D}${libexecdir}
}

FILES:${PN} += "${libexecdir}/usp-pa-vendor-plume.so"
