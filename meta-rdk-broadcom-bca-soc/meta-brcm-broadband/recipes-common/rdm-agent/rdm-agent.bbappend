
# In broadband (non-RDKV / non-CPC) builds, librdmopenssl.la and rdm_rsa_signature_verify.h
# are not created during compile. Create temporary dummy files in do_install:prepend so
# base recipe's do_install_append install commands succeed, then remove them in do_install:append.
do_install:prepend() {
    mkdir -p ${B}
    mkdir -p ${S}/src/rdm-cpc/rdm
    if [ ! -f ${B}/librdmopenssl.la ]; then
        touch ${B}/librdmopenssl.la
        touch ${B}/.dummy_librdmopenssl
    fi
    if [ ! -f ${S}/src/rdm-cpc/rdm/rdm_rsa_signature_verify.h ]; then
        touch ${S}/src/rdm-cpc/rdm/rdm_rsa_signature_verify.h
        touch ${S}/.dummy_rdm_rsa_signature_verify
    fi
}

do_install:append() {
    if [ -f ${B}/.dummy_librdmopenssl ]; then
        rm -f ${D}${libdir}/librdmopenssl.la
        rm -f ${B}/librdmopenssl.la ${B}/.dummy_librdmopenssl
        rmdir ${D}${libdir} 2>/dev/null || true
    fi
    if [ -f ${S}/.dummy_rdm_rsa_signature_verify ]; then
        rm -f ${D}${includedir}/rdm/rdm_rsa_signature_verify.h
        rm -f ${S}/src/rdm-cpc/rdm/rdm_rsa_signature_verify.h ${S}/.dummy_rdm_rsa_signature_verify
        rmdir ${D}${includedir}/rdm 2>/dev/null || true
        rmdir ${D}${includedir} 2>/dev/null || true
    fi
}
