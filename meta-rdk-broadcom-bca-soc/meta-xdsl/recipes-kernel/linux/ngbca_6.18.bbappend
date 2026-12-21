do_install:append() {
    # install adsl firmware
    install -d ${D}/etc/adsl
    install -D -m 0644 ${S}/bcmdrivers/broadcom/char/adsl/impl1/adsl_phy.bin \
       --target-directory=${D}/etc/adsl
}
