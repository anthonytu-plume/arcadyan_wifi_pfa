do_compile:prepend() {
    sed -i 's/"{ global:/"JANSSON_V1 { global:/g' ${WORKDIR}/${BPN}-${PV}/configure
}
