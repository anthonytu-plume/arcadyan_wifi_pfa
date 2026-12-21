FILESEXTRAPATHS:prepend := "${THISDIR}/hal-dhcpv4c-generic:"
SRC_URI:append = " \
    file://dhcpv4c_api.c \
"

do_configure:prepend(){
    rm ${S}/dhcpv4c_api.c
    ln -sf ${WORKDIR}/dhcpv4c_api.c ${S}/dhcpv4c_api.c
}

