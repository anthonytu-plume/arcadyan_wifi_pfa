# Broadocm image maker expect the tools are under /mtd-utils/.
FILES:${PN}:class-native += "${sbindir}/mtd-utils"
do_install:append:class-native()  {
    install -d ${D}/${sbindir}/mtd-utils
    ln -s ../sumtool ${D}/${sbindir}/mtd-utils/sumtool
    ln -s ../mkfs.ubifs ${D}/${sbindir}/mtd-utils/mkfs.ubifs
}
