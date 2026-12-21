FILES:${PN}:class-native += "${sbindir}/local_install"
do_install:class-native:append()  {
    install -d ${D}/${sbindir}
    install -d ${D}/${sbindir}/local_install
    install -m0755 ${B}/ext4_utils/make_ext4fs ${D}/${sbindir}/local_install
}
